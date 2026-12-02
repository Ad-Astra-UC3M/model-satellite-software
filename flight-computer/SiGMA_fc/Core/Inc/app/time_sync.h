/**
 * - Hora de misión: fecha y hora del RTC (Día/Mes/Año, H/M/S).
 * - El RTC sigue contando aunque la MCU se reinicie (ver persist.h y rtc.c).
 * - Se ajusta desde tierra con el comando SET_TIME.
 */
#ifndef TIME_SYNC_H
#define TIME_SYNC_H

#include <stdbool.h>
#include <stddef.h>

/** Escribe la hora de misión como "dd/mm/aaaa hh:mm:ss" (necesita al menos 20 caracteres). */
void time_sync_format(char *out, size_t size);

/**
 * Ajusta el RTC a partir de un texto "dd/mm/aaaa hh:mm:ss".
 * @return true si el texto es válido y el RTC se ha ajustado.
 */
bool time_sync_set_from_string(const char *text);

#endif /* TIME_SYNC_H */
