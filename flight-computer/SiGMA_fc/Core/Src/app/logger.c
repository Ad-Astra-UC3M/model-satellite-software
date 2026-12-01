#include "logger.h"
#include "board_config.h"
#include "fatfs.h"     // FatFs + USERFatFS, USERFile, USERPath (generados por CubeMX)
#include "rtc.h"       // hrtc, para la hora de misión
#include <stdio.h>     // snprintf

#define LOG_MAX_FILES  1000   // LOG000.CSV ... LOG999.CSV

static bool log_open = false;   // ¿hay un archivo abierto y listo?

/* Fila 1: títulos (orden del apartado 2.4).  Fila 2: unidades. */
static const char HEADER_TITLES[] =
    "PACKET NUMBER,SATELLITE STATUS,ERROR CODE,MISSION TIME,PRESSURE,"
    "ALTITUDE,DESCENT RATE,TEMP,BATTERY VOLTAGE,GPS LATITUDE,"
    "GPS LONGITUDE,GPS ALTITUDE,PITCH,ROLL,YAW,DLDLDL,TEAM NUMBER\r\n";

static const char HEADER_UNITS[] =
    "-,-,-,hh:mm:ss,Pa,"
    "m,m/s,C,V,deg,"
    "deg,m,deg,deg,deg,-,-\r\n";


/** Escribe un texto completo en el archivo abierto. */
static bool write_text(const char *text, UINT len)
{
    UINT written = 0;
    if (f_write(&USERFile, text, len, &written) != FR_OK) return false;
    return written == len;
}

/** Monta el nombre "0:/LOG007.CSV" para el número n. */
static void make_name(char *name, size_t size, unsigned n)
{
    snprintf(name, size, "%sLOG%03u.CSV", USERPath, n);
}

/** Busca el primer número de LOG que todavía no existe en la tarjeta. */
static unsigned first_free_number(void)
{
    char name[20];
    FILINFO info;
    unsigned n;
    for (n = 0; n < LOG_MAX_FILES; n++) {
        make_name(name, sizeof(name), n);
        if (f_stat(name, &info) == FR_NO_FILE) break;
    }
    return n;   // LOG_MAX_FILES si la tarjeta está "llena" de LOGs
}


bool logger_init(bool resume_flight)
{
    char name[20];
    log_open = false;

    // 1. Montar la tarjeta (el 1 = montarla YA, para saber si funciona)
    if (f_mount(&USERFatFS, USERPath, 1) != FR_OK) return false;

    unsigned next = first_free_number();

    // 2a. Vuelo en curso → reabrir el último LOG y seguir al final
    if (resume_flight && next > 0) {
        make_name(name, sizeof(name), next - 1);
        if (f_open(&USERFile, name, FA_OPEN_APPEND | FA_WRITE) != FR_OK) return false;
        log_open = true;
        return true;   // sin cabecera: ya la tiene
    }

    // 2b. Arranque normal → LOG nuevo con cabecera
    if (next >= LOG_MAX_FILES) return false;
    make_name(name, sizeof(name), next);
    if (f_open(&USERFile, name, FA_CREATE_NEW | FA_WRITE) != FR_OK) return false;

    if (!write_text(HEADER_TITLES, sizeof(HEADER_TITLES) - 1)) return false;
    if (!write_text(HEADER_UNITS,  sizeof(HEADER_UNITS)  - 1)) return false;
    if (f_sync(&USERFile) != FR_OK) return false;

    log_open = true;
    return true;
}

bool logger_write(const sat_data_t *s)
{
    if (!log_open) return false;

    // Hora de misión desde el RTC (más adelante la ajustará time_sync).
    // Ojo: la HAL exige leer la fecha DESPUÉS de la hora, aunque no la usemos.
    RTC_TimeTypeDef t = {0};
    RTC_DateTypeDef d = {0};
    HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN);

    char line[256];
    int len = snprintf(line, sizeof(line),
        "%lu,%u,%s,%02u:%02u:%02u,%.1f,"
        "%.1f,%.2f,%.1f,%.2f,%.6f,"
        "%.6f,%.1f,%.1f,%.1f,%.1f,%s,%s\r\n",
        (unsigned long)s->packet_number,
        (unsigned)s->status,
        s->error_code,
        (unsigned)t.Hours, (unsigned)t.Minutes, (unsigned)t.Seconds,
        s->pressure_pa,
        s->altitude_m,
        s->descent_rate,
        s->temperature_c,
        s->vbat,
        s->gps_lat,
        s->gps_lon,
        s->gps_alt,
        s->pitch, s->roll, s->yaw,
        LOG_DLDLDL,
        TEAM_NUMBER);

    if (len <= 0 || len >= (int)sizeof(line)) return false;
    if (!write_text(line, (UINT)len)) return false;

    // f_sync = guardar YA en la tarjeta. Si se corta la corriente,
    // como mucho se pierde la última línea.
    return f_sync(&USERFile) == FR_OK;
}
