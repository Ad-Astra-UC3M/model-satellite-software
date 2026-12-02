#include "time_sync.h"
#include "rtc.h"     // hrtc
#include <stdio.h>   // snprintf, sscanf

void time_sync_format(char *out, size_t size)
{
    RTC_TimeTypeDef t = {0};
    RTC_DateTypeDef d = {0};
    // Ojo: la HAL exige leer la fecha DESPUÉS de la hora (si no, el RTC se queda bloqueado)
    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

    snprintf(out, size, "%02u/%02u/%04u %02u:%02u:%02u",
             (unsigned)d.Date, (unsigned)d.Month, 2000u + d.Year,
             (unsigned)t.Hours, (unsigned)t.Minutes, (unsigned)t.Seconds);
}

bool time_sync_set_from_string(const char *text)
{
    unsigned day, month, year, hour, min, sec;
    if (sscanf(text, "%u/%u/%u %u:%u:%u", &day, &month, &year, &hour, &min, &sec) != 6) return false;

    // Comprobar rangos (el RTC solo guarda el año con 2 cifras: 2000–2099)
    if (day < 1 || day > 31 || month < 1 || month > 12) return false;
    if (year < 2000 || year > 2099) return false;
    if (hour > 23 || min > 59 || sec > 59) return false;

    RTC_TimeTypeDef t = {0};
    t.Hours   = (uint8_t)hour;
    t.Minutes = (uint8_t)min;
    t.Seconds = (uint8_t)sec;
    t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    t.StoreOperation = RTC_STOREOPERATION_RESET;

    RTC_DateTypeDef d = {0};
    d.WeekDay = RTC_WEEKDAY_MONDAY;   // no se usa
    d.Date    = (uint8_t)day;
    d.Month   = (uint8_t)month;
    d.Year    = (uint8_t)(year - 2000);

    if (HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN) != HAL_OK) return false;
    if (HAL_RTC_SetDate(&hrtc, &d, RTC_FORMAT_BIN) != HAL_OK) return false;
    return true;
}
