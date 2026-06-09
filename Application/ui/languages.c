#include "languages.h"

#include <stddef.h>

typedef struct {
    const char *key;
    const char *localized[UI_LANGUAGE_COUNT];
} language_text_t;

static ui_language_t s_active_language = UI_LANGUAGE_ENGLISH;
static uint32_t s_language_revision = 0U;

static const language_text_t g_text_map[] = {
    { "TXT_SETTINGS",              { "SETTINGS", "CONFIGURAÇÕES", "CONFIGURACIÓN", "НАСТРОЙКИ", "EINSTELLUNGEN" } },
    { "TXT_PARAMETERS",            { "PARAMETERS", "PARÂMETROS", "PARÁMETROS", "ПАРАМЕТРЫ", "PARAMETER" } },
    { "TXT_LANGUAGE",              { "LANGUAGE", "IDIOMA", "IDIOMA", "ЯЗЫК", "SPRACHE" } },
    { "TXT_OPERATING_PROFILE",     { "OPERATING PROFILE", "PERFIL DE OPERAÇÃO", "PERFIL OPERATIVO", "РАБОЧИЙ ПРОФИЛЬ", "BETRIEBSPROFIL" } },
    { "TXT_DISPLAY_BRIGHTNESS",    { "BRIGHTNESS", "BRILHO", "BRILLO PANTALLA", "ЯРКОСТЬ ДИСПЛЕЯ", "DISPLAYHELLIGKEIT" } },
    { "TXT_AUDIO_VOLUME",          { "AUDIO VOLUME", "VOLUME DE ÁUDIO", "VOLUMEN DE AUDIO", "ГРОМКОСТЬ АУДИО", "AUDIOLAUTSTÄRKE" } },
    { "TXT_DATE_AND_TIME",         { "DATE AND TIME", "DATA E HORA", "FECHA Y HORA", "ДАТА И ВРЕМЯ", "DATUM UND UHRZEIT" } },
    { "TXT_BLANK",                 { "BLANK", "EM BRANCO", "EN BLANCO", "ПУСТО", "LEER" } },
    { "TXT_ABOUT",                 { "ABOUT", "SOBRE", "ACERCA DE", "О ПРОГРАММЕ", "INFO" } },
    { "TXT_ENGLISH",               { "ENGLISH", "INGLÊS", "INGLÉS", "АНГЛИЙСКИЙ", "ENGLISCH" } },
    { "TXT_PORTUGUESE",            { "PORTUGUESE", "PORTUGUÊS", "PORTUGUÉS", "ПОРТУГАЛЬСКИЙ", "PORTUGIESISCH" } },
    { "TXT_SPANISH",               { "SPANISH", "ESPANHOL", "ESPAÑOL", "ИСПАНСКИЙ", "SPANISCH" } },
    { "TXT_RUSSIAN",               { "RUSSIAN", "RUSSO", "RUSO", "РУССКИЙ", "RUSSISCH" } },
    { "TXT_GERMAN",                { "GERMAN", "ALEMÃO", "ALEMÁN", "НЕМЕЦКИЙ", "DEUTSCH" } },
    { "TXT_RESTRICTED_ACCESS",     { "RESTRICTED ACCESS", "ACESSO RESTRITO", "ACCESO RESTRINGIDO", "ОГРАНИЧЕННЫЙ ДОСТУП", "EINGESCHRÄNKTER ZUGANG" } },
    { "TXT_RESTRICTED",            { "RESTRICTED", "RESTRITO", "RESTRINGIDO", "ОГРАНИЧЕНО", "EINGESCHRÄNKT" } },
    { "TXT_ALARMS",                { "ALARMS", "ALARMES", "ALARMAS", "ТРЕВОГИ", "ALARME" } },
    { "TXT_APPLY",                 { "APPLY", "APLICAR", "APLICAR", "ПРИМЕНИТЬ", "ANWENDEN" } },
    { "TXT_ABOUT_TITLE",           { "ABOUT THIS DEMO", "SOBRE ESTA DEMONSTRAÇÃO", "ACERCA DE ESTA DEMO", "ОБ ЭТОЙ ДЕМОНСТРАЦИИ", "ÜBER DIESE DEMO" } },
    { "TXT_STATE_STOPPED",         { "STOPPED", "PARADO", "DETENIDO", "ОСТАНОВЛЕН", "ANGEHALTEN" } },
    { "TXT_STATE_STARTING",        { "STARTING", "INICIANDO", "INICIANDO", "ЗАПУСК", "STARTET" } },
    { "TXT_STATE_RUNNING",         { "RUNNING", "EM EXECUÇÃO", "EN MARCHA", "РАБОТАЕТ", "LÄUFT" } },
    { "TXT_STATE_PAUSED",          { "PAUSED", "PAUSADO", "PAUSADO", "ПАУЗА", "PAUSIERT" } },
    { "TXT_STATE_WARNING",         { "WARNING", "AVISO", "ADVERTENCIA", "ПРЕДУПРЕЖДЕНИЕ", "WARNUNG" } },
    { "TXT_STATE_ALARM",           { "ALARM", "ALARME", "ALARMA", "АВАРИЯ", "ALARM" } },
    { "TXT_LOG_LANGUAGE_CHANGED",  { "LANGUAGE CHANGED", "IDIOMA ALTERADO", "IDIOMA CAMBIADO", "ЯЗЫК ИЗМЕНЁН", "SPRACHE GEÄNDERT" } },
    { "TXT_LOG_MODE_CHANGED",      { "MODE CHANGED", "MODO ALTERADO", "MODO CAMBIADO", "РЕЖИМ ИЗМЕНЁН", "MODUS GEÄNDERT" } },
    { "TXT_LOG_TEMPERATURE_ABOVE_LIMIT", { "TEMPERATURE ABOVE LIMIT", "TEMPERATURA ACIMA DO LIMITE", "TEMPERATURA POR ENCIMA DEL LÍMITE", "ТЕМПЕРАТУРА ВЫШЕ ПРЕДЕЛА", "TEMPERATUR UBER GRENZWERT" } },
    { "TXT_LOG_TEMPERATURE_WARNING",  { "TEMPERATURE WARNING", "ALERTA DE TEMPERATURA", "ADVERTENCIA DE TEMPERATURA", "ПРЕДУПРЕЖДЕНИЕ ПО ТЕМПЕРАТУРЕ", "TEMPERATURWARNUNG" } },
    { "TXT_LOG_PROCESS_STARTED",   { "PROCESS STARTED", "PROCESSO INICIADO", "PROCESO INICIADO", "ПРОЦЕСС ЗАПУЩЕН", "PROZESS GESTARTET" } },
    { "TXT_LOG_PROCESS_STOPPED",   { "PROCESS STOPPED", "PROCESSO PARADO", "PROCESO DETENIDO", "ПРОЦЕСС ОСТАНОВЛЕН", "PROZESS GESTOPPT" } },
    { "TXT_LOG_SENSOR_ERROR_SIMULATED", { "SENSOR ERROR SIMULATED", "ERRO DE SENSOR SIMULADO", "ERROR DE SENSOR SIMULADO", "СМОДЕЛИРОВАНА ОШИБКА ДАТЧИКА", "SENSORFEHLER SIMULIERT" } },
    { "TXT_LOG_SENSOR_ERROR_CLEARED", { "SENSOR ERROR CLEARED", "ERRO DE SENSOR LIMPO", "ERROR DE SENSOR RESTABLECIDO", "ОШИБКА ДАТЧИКА СБРОШЕНА", "SENSORFEHLER BEHOBEN" } },
    { "TXT_LOG_SETPOINT_CHANGED",  { "SETPOINT CHANGED", "SETPOINT ALTERADO", "SETPOINT CAMBIADO", "УСТАВКА ИЗМЕНЕНА", "SOLLWERT GEÄNDERT" } },
    { "TEMPERATURE",               { "TEMPERATURE", "TEMPERATURA", "TEMPERATURA", "ТЕМПЕРАТУРА", "TEMPERATUR" } },
    { "SET",                       { "SET", "AJUSTE", "AJUSTE", "УСТ.", "SOLL" } },
};

static int Languages_KeyEquals(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return 0;
    }

    while (*a != '\0' && *b != '\0') {
        if (*a != *b) {
            return 0;
        }
        a++;
        b++;
    }

    return (*a == '\0' && *b == '\0');
}

const char *Languages_Translate(const char *key) {
    size_t i;

    if (key == NULL) {
        return "";
    }

    for (i = 0; i < (sizeof(g_text_map) / sizeof(g_text_map[0])); ++i) {
        if (Languages_KeyEquals(g_text_map[i].key, key)) {
            return g_text_map[i].localized[(uint8_t)s_active_language];
        }
    }

    return key;
}

void Languages_SetLanguage(ui_language_t language) {
    if (language >= UI_LANGUAGE_COUNT) {
        return;
    }

    if (s_active_language == language) {
        return;
    }

    s_active_language = language;
    s_language_revision++;
}

ui_language_t Languages_GetLanguage(void) {
    return s_active_language;
}

uint32_t Languages_GetRevision(void) {
    return s_language_revision;
}
