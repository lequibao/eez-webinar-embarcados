/**
  ******************************************************************************
  * @file    svc_audio.c
  * @brief   Audio service — FreeRTOS task driving I2S (SAI1 DMA)
  *
  *          Other tasks interact via SvcAudio_PlayFlash() / SvcAudio_StopAll()
  *          which post commands to an internal queue. Priority-based
  *          preemption: higher priority commands interrupt current playback;
  *          lower/equal are queued.
  ******************************************************************************
  */
#include "svc_audio.h"
#include "sai.h"
#include "dcache.h"
#include "main.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "task.h"

/* ========================================================================== */
/*                      Configuration                                         */
/* ========================================================================== */

#define AUDIO_TASK_STACK_WORDS   512U
#define AUDIO_CMD_QUEUE_DEPTH    8U
#define AUDIO_PENDING_DEPTH      4U
#define AUDIO_TICK_MS            10U

/* DMA circular buffer: 2048 samples = 4096 bytes.
 * Each half = 1024 samples fed to SAI while the other half is refilled.     */
#define DMA_BUF_SAMPLES          2048U
#define DMA_HALF_SAMPLES         (DMA_BUF_SAMPLES / 2U)

/* ========================================================================== */
/*                      Internal types                                        */
/* ========================================================================== */

typedef enum {
    AUDIO_CMD_I2S_PLAY,
    AUDIO_CMD_STOP_ALL,
} AudioCommand_t;

typedef struct {
    AudioCommand_t cmd;
    uint8_t        priority;
    const int16_t *samples;
    uint32_t       count;
    uint8_t        vol;
    int8_t         repeat;
} AudioRequest_t;

/* ========================================================================== */
/*                      Static data                                           */
/* ========================================================================== */

/* -- Task / queue --------------------------------------------------------- */
static osThreadId_t       s_task_id;
static osMessageQueueId_t s_cmd_queue;
static TaskHandle_t       s_task_handle;

static const osThreadAttr_t s_task_attr = {
    .name       = "audioTask",
    .priority   = (osPriority_t)osPriorityNormal,
    .stack_size = AUDIO_TASK_STACK_WORDS * 4
};

/* -- I2S (SAI1 DMA) ------------------------------------------------------ */
static int16_t s_dma_buf[DMA_BUF_SAMPLES] __attribute__((aligned(32)));

static volatile const int16_t *s_i2s_samples;
static volatile uint32_t       s_i2s_count;
static volatile uint32_t       s_i2s_pos;
static volatile uint32_t       s_i2s_played_samples;
static volatile uint32_t       s_i2s_total_play_samples;
static volatile uint8_t        s_i2s_vol;
static volatile int8_t         s_i2s_repeat;
static volatile uint8_t        s_i2s_done;
static uint8_t                 s_i2s_priority;
static volatile uint8_t        s_i2s_active;
static uint32_t                s_i2s_start_tick;
static uint32_t                s_i2s_duration_ms;

/* I2S pending queue */
static AudioRequest_t s_i2s_pending[AUDIO_PENDING_DEPTH];
static uint8_t        s_i2s_pending_count;

/* ========================================================================== */
/*                      Forward declarations                                  */
/* ========================================================================== */

static void AudioTask(void *argument);
static void ProcessCommand(const AudioRequest_t *req);
static void CheckI2sCompletion(void);
static void OnI2sHalfPlayed(void);

static void StartI2sPlayback(const AudioRequest_t *req);
static void StopI2sChannel(void);
static void FillHalf(int16_t *dest, uint32_t num_samples);
static uint8_t ReadSongVolumePct(void);

static bool PendingInsert(AudioRequest_t *queue, uint8_t *count,
                          const AudioRequest_t *req);
static bool PendingPopHighest(AudioRequest_t *queue, uint8_t *count,
                              AudioRequest_t *out);

/* ========================================================================== */
/*                      Public API                                            */
/* ========================================================================== */

void SvcAudio_Start(void)
{
    s_cmd_queue = osMessageQueueNew(AUDIO_CMD_QUEUE_DEPTH,
                                    sizeof(AudioRequest_t), NULL);
    s_task_id   = osThreadNew(AudioTask, NULL, &s_task_attr);
}

SoundStatus SvcAudio_PlayFlash(const int16_t *samples, uint32_t sample_count,
                               uint8_t volume_pct, int8_t repeat,
                               uint8_t priority)
{
    if (samples == NULL || sample_count == 0u) {
        return SOUND_ERR_NULL_PTR;
    }

    AudioRequest_t req;
    req.cmd      = AUDIO_CMD_I2S_PLAY;
    req.priority = priority;
    req.samples  = samples;
    req.count    = sample_count;
    req.vol      = volume_pct;
    req.repeat   = repeat;

    if (osMessageQueuePut(s_cmd_queue, &req, 0, 0) != osOK) {
        return SOUND_ERR_BUFFER_OVERFLOW;
    }
    return SOUND_OK;
}

SoundStatus SvcAudio_StopAll(void)
{
    AudioRequest_t req;
    req.cmd      = AUDIO_CMD_STOP_ALL;
    req.priority = 255u;
    req.samples  = NULL;
    req.count    = 0u;
    req.vol      = 0u;
    req.repeat   = 0;

    if (osMessageQueuePut(s_cmd_queue, &req, 0, 0) != osOK) {
        return SOUND_ERR_BUFFER_OVERFLOW;
    }
    return SOUND_OK;
}

/* ========================================================================== */
/*                      Pending queue helpers                                  */
/* ========================================================================== */

/** Insert into pending array sorted by priority (highest first).
 *  Returns false if queue is full. */
static bool PendingInsert(AudioRequest_t *queue, uint8_t *count,
                          const AudioRequest_t *req)
{
    if (*count >= AUDIO_PENDING_DEPTH) {
        return false;
    }

    uint8_t pos = *count;
    for (uint8_t i = 0; i < *count; i++) {
        if (req->priority > queue[i].priority) {
            pos = i;
            break;
        }
    }

    for (uint8_t i = *count; i > pos; i--) {
        queue[i] = queue[i - 1u];
    }

    queue[pos] = *req;
    (*count)++;
    return true;
}

static bool PendingPopHighest(AudioRequest_t *queue, uint8_t *count,
                              AudioRequest_t *out)
{
    if (*count == 0u) {
        return false;
    }

    *out = queue[0];

    for (uint8_t i = 0; i + 1u < *count; i++) {
        queue[i] = queue[i + 1u];
    }
    (*count)--;
    return true;
}

/* ========================================================================== */
/*                      Command processing                                    */
/* ========================================================================== */

static void ProcessCommand(const AudioRequest_t *req)
{
    switch (req->cmd) {

    case AUDIO_CMD_I2S_PLAY:
        if (s_i2s_active && req->priority <= s_i2s_priority) {
            PendingInsert(s_i2s_pending, &s_i2s_pending_count, req);
        } else {
            if (s_i2s_active) {
                StopI2sChannel();
            }
            StartI2sPlayback(req);
        }
        break;

    case AUDIO_CMD_STOP_ALL:
        StopI2sChannel();
        s_i2s_pending_count = 0u;
        break;
    }
}

/* ========================================================================== */
/*                      I2S channel                                           */
/* ========================================================================== */

/**
 * Fill one half of the DMA buffer from the current source.
 * Applies software volume scaling. Called from ISR context.
 */
static void FillHalf(int16_t *dest, uint32_t num_samples)
{
    uint32_t pos    = s_i2s_pos;
    uint32_t total  = s_i2s_count;
    uint8_t  vol    = s_i2s_vol;
    uint32_t filled = 0u;

    while (filled < num_samples) {
        if (pos >= total) {
            if (s_i2s_repeat == SOUND_REPEAT_INFINITE) {
                pos = 0u;
            } else if (s_i2s_repeat > 0) {
                s_i2s_repeat--;
                pos = 0u;
            } else {
                for (uint32_t i = filled; i < num_samples; i++) {
                    dest[i] = 0;
                }
                s_i2s_pos = total;
                goto flush;
            }
        }

        uint32_t remaining_src = total - pos;
        uint32_t remaining_dst = num_samples - filled;
        uint32_t chunk = (remaining_src < remaining_dst)
                         ? remaining_src : remaining_dst;

        for (uint32_t i = 0; i < chunk; i++) {
            int32_t scaled = ((int32_t)s_i2s_samples[pos + i] * vol) / 100;
            dest[filled + i] = (int16_t)scaled;
        }
        pos    += chunk;
        filled += chunk;
    }

    s_i2s_pos = pos;

flush:
    HAL_DCACHE_CleanByAddr(&hdcache1, (uint32_t *)dest,
                           num_samples * sizeof(int16_t));
}

static uint8_t s_song_volume_pct = 100u;

void SvcAudio_SetSongVolumePct(uint8_t volume_pct)
{
    if (volume_pct > 100u) {
        volume_pct = 100u;
    }
    s_song_volume_pct = volume_pct;
}

uint8_t SvcAudio_GetSongVolumePct(void)
{
    return s_song_volume_pct;
}

static uint8_t ReadSongVolumePct(void)
{
    return s_song_volume_pct;
}

static void OnI2sHalfPlayed(void)
{
    if (!s_i2s_active) {
        return;
    }

    if (s_i2s_played_samples <= (UINT32_MAX - DMA_HALF_SAMPLES)) {
        s_i2s_played_samples += DMA_HALF_SAMPLES;
    } else {
        s_i2s_played_samples = UINT32_MAX;
    }

    if (s_i2s_repeat != SOUND_REPEAT_INFINITE &&
        s_i2s_played_samples >= s_i2s_total_play_samples) {
        s_i2s_done = 1u;

        if (s_task_handle != NULL) {
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            vTaskNotifyGiveFromISR(s_task_handle, &xHigherPriorityTaskWoken);
            portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
        }
    }
}

/* -- SAI DMA callbacks (ISR context) -------------------------------------- */

void HAL_SAI_TxHalfCpltCallback(SAI_HandleTypeDef *hsai)
{
    (void)hsai;
    OnI2sHalfPlayed();
    FillHalf(&s_dma_buf[0], DMA_HALF_SAMPLES);
}

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai)
{
    (void)hsai;
    OnI2sHalfPlayed();
    FillHalf(&s_dma_buf[DMA_HALF_SAMPLES], DMA_HALF_SAMPLES);
}

static void StartI2sPlayback(const AudioRequest_t *req)
{
    uint32_t effective_vol;
    uint32_t total_samples;

    s_i2s_samples = req->samples;
    s_i2s_count   = req->count;
    effective_vol = ((uint32_t)req->vol * ReadSongVolumePct()) / 100u;
    if (effective_vol > 100u) {
        effective_vol = 100u;
    }
    s_i2s_vol            = (uint8_t)effective_vol;
    s_i2s_repeat         = req->repeat;
    s_i2s_pos            = 0u;
    s_i2s_played_samples = 0u;
    s_i2s_done           = 0u;
    s_i2s_priority       = req->priority;

    total_samples = req->count;
    if (req->repeat > 0) {
        total_samples *= (uint32_t)(req->repeat + 1);
    }
    s_i2s_total_play_samples = total_samples;
    s_i2s_duration_ms = (total_samples * 1000u) / 16000u;
    s_i2s_start_tick  = HAL_GetTick();

    /* Pre-fill both halves */
    FillHalf(&s_dma_buf[0],               DMA_HALF_SAMPLES);
    FillHalf(&s_dma_buf[DMA_HALF_SAMPLES], DMA_HALF_SAMPLES);

    /* Enable amplifier and let it settle */
    HAL_GPIO_WritePin(AUDIO_ENABLE_GPIO_Port, AUDIO_ENABLE_Pin, GPIO_PIN_SET);
    osDelay(10);

    HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t *)s_dma_buf, DMA_BUF_SAMPLES);
    s_i2s_active = 1u;
}

static void StopI2sChannel(void)
{
    if (!s_i2s_active) {
        return;
    }

    HAL_SAI_DMAStop(&hsai_BlockA1);
    HAL_GPIO_WritePin(AUDIO_ENABLE_GPIO_Port, AUDIO_ENABLE_Pin, GPIO_PIN_RESET);

    s_i2s_active             = 0u;
    s_i2s_played_samples     = 0u;
    s_i2s_total_play_samples = 0u;
    s_i2s_done               = 0u;
    s_i2s_priority           = 0u;
}

static void CheckI2sCompletion(void)
{
    if (!s_i2s_active) {
        return;
    }

    uint32_t elapsed = HAL_GetTick() - s_i2s_start_tick;
    bool timed_out = (s_i2s_repeat != SOUND_REPEAT_INFINITE) &&
                     (elapsed >= s_i2s_duration_ms + 100u);

    if (!s_i2s_done && !timed_out) {
        return;
    }

    StopI2sChannel();

    AudioRequest_t next;
    if (PendingPopHighest(s_i2s_pending, &s_i2s_pending_count, &next)) {
        StartI2sPlayback(&next);
    }
}

/* ========================================================================== */
/*                      Task body                                             */
/* ========================================================================== */

static void AudioTask(void *argument)
{
    (void)argument;

    s_task_handle = xTaskGetCurrentTaskHandle();

    for (;;) {
        AudioRequest_t req;

        osStatus_t qs = osMessageQueueGet(s_cmd_queue, &req, NULL,
                                          AUDIO_TICK_MS);
        if (qs == osOK) {
            ProcessCommand(&req);
        }

        CheckI2sCompletion();
    }
}
