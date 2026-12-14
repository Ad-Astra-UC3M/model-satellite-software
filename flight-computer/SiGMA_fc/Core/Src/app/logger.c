#include "logger.h"
#include "fatfs.h"     // FatFs + USERFatFS, USERFile, USERPath (generados por CubeMX)
#include <stdio.h>     // snprintf
#include <string.h>    // strlen

#define LOG_MAX_FILES  1000   // LOG000.CSV ... LOG999.CSV

static bool log_open = false;   // ¿hay un archivo abierto y listo?

/* Fila 1: títulos (orden del apartado 2.4).  Fila 2: unidades.
 * Tienen que coincidir con las columnas que monta telemetry_build() (telemetry.c). */
static const char HEADER_TITLES[] =
    "PACKET NUMBER,SATELLITE STATUS,ERROR CODE,MISSION TIME,PRESSURE,"
    "ALTITUDE,DESCENT RATE,TEMP,BATTERY VOLTAGE,GPS LATITUDE,"
    "GPS LONGITUDE,GPS ALTITUDE,PITCH,ROLL,YAW,DLDLDL,TEAM NUMBER\r\n";

static const char HEADER_UNITS[] =
    "-,-,-,dd/mm/aaaa hh:mm:ss,Pa,"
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

bool logger_write_line(const char *line)
{
    if (!log_open) return false;

    if (!write_text(line, (UINT)strlen(line))) return false;
    if (!write_text("\r\n", 2)) return false;

    // f_sync = guardar YA en la tarjeta. Si se corta la corriente,
    // como mucho se pierde la última línea.
    return f_sync(&USERFile) == FR_OK;
}

bool logger_close(void)
{
    if (!log_open) return false;
    log_open = false;
    return f_close(&USERFile) == FR_OK;
}
