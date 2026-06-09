/*********************
 *      INCLUDES
 *********************/

#include "lvgl_port.h"
#include "lvgl/lvgl.h"
#include "stm32u5xx_hal.h"
#include "main.h"
#include "ltdc.h"
#include "svc_power_state.h"
#include <string.h>

extern I2C_HandleTypeDef hi2c2;
extern uint8_t __ltdc_fb1_start__;
extern uint8_t __ltdc_fb2_start__;

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

void touch_read(lv_indev_t * indev, lv_indev_data_t * data);

/**********************
 *  STATIC VARIABLES
 **********************/

static volatile bool do_sample_touch = false;
static const uint32_t TOUCH_I2C_TIMEOUT_MS = 10U;

/* Live Expressions debug mirrors for touch state. */
volatile int32_t g_touch_dbg_x = -1;
volatile int32_t g_touch_dbg_y = -1;
volatile uint8_t g_touch_dbg_pressed = 0U;
volatile uint8_t g_touch_dbg_touches = 0U;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lvgl_port_init(void)
{
    lv_init();

    lv_tick_set_cb(HAL_GetTick);

    /*
     * Use double-buffered direct mode at full 800x480 RGB565.
     * This lets LTDC swap framebuffers at vertical blanking and avoids tearing.
     */
    void *fb_adr_1 = (void *)&__ltdc_fb1_start__;
    void *fb_adr_2 = (void *)&__ltdc_fb2_start__;
    const size_t fb_size = 800U * 480U * 2U;

    memset(fb_adr_1, 0, fb_size);
    memset(fb_adr_2, 0, fb_size);

    if (HAL_LTDC_SetAddress(&hltdc, (uint32_t)fb_adr_1, 0) != HAL_OK) {
        Error_Handler();
    }
    lv_st_ltdc_create_direct(fb_adr_1, fb_adr_2, 0);

    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read);
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == TP_IRQ_Pin)
    {
        do_sample_touch = true;
    }
    else if (GPIO_Pin == PW_SW_Pin)
    {
        SvcPowerState_NotifyButtonFromISR();
    }
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

void touch_read(lv_indev_t * indev, lv_indev_data_t * data)
{
    if (!SvcPowerState_IsInputEnabled()) {
        data->state = LV_INDEV_STATE_RELEASED;
        g_touch_dbg_pressed = 0U;
        g_touch_dbg_touches = 0U;
        return;
    }

//    NVIC_DisableIRQ(EXTI5_IRQn);
	NVIC_DisableIRQ(EXTI1_IRQn);

    uint8_t touches = 0;

    if (do_sample_touch)
    {
        uint8_t buf[4];
        const uint8_t STATUS_REG = 0x02;      // FT5x26 TD_STATUS (touch count)
        const uint8_t TOUCH_POS_REG = 0x03;   // FT5x26 P1_XH (first point block)

        // read touch count
        HAL_I2C_Mem_Read(&hi2c2, 0x70, STATUS_REG, I2C_MEMADD_SIZE_8BIT,
                         &touches, 1, HAL_MAX_DELAY);

        if (touches > 0)
        {
            // Read first touch X/Y (ignore event/ID/weight/area).
            if (HAL_I2C_Mem_Read(&hi2c2, 0x70, TOUCH_POS_REG, I2C_MEMADD_SIZE_8BIT,
                                 buf, sizeof(buf), TOUCH_I2C_TIMEOUT_MS) == HAL_OK) {
                data->point.x = (lv_coord_t)(((buf[0] & 0x0Fu) << 8) | buf[1]);
                data->point.y = (lv_coord_t)(((buf[2] & 0x0Fu) << 8) | buf[3]);
            }
        }

        do_sample_touch = false;
    }

//    NVIC_EnableIRQ(EXTI5_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    data->state = (touches > 0) ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;

    g_touch_dbg_x = (int32_t)data->point.x;
    g_touch_dbg_y = (int32_t)data->point.y;
    g_touch_dbg_pressed = (data->state == LV_INDEV_STATE_PRESSED) ? 1U : 0U;
    g_touch_dbg_touches = touches;
}
