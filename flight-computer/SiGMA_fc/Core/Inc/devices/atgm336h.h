/**
 * - GPS ATGM336H por USART1 (PA9/PA10, 9600 baudios) con recepción por DMA.
 * - Envía frases NMEA una vez por segundo; nmea.c las interpreta.
 * - El pulso PPS (PB3) llega una vez por segundo cuando hay fix; aquí solo se cuenta.
 * - Sin cielo abierto (dentro de casa) normalmente no hay fix: es normal.
 */
#ifndef ATGM336H_H
#define ATGM336H_H

#include <stdbool.h>
#include <stdint.h>
#include "nmea.h"

/** Arranca la recepción por DMA. @return true si ha ido bien. */
bool atgm336h_init(void);

/** Procesa lo recibido desde la última llamada. Llamar a menudo (cada 50 ms basta). */
void atgm336h_update(void);

/**
 * Copia los últimos datos del GPS.
 * @return true si hay fix y los datos son recientes (< GPS_TIMEOUT_MS).
 */
bool atgm336h_get(nmea_data_t *out);

/** true si están llegando frases del GPS (aunque no haya fix): sirve para comprobar el cableado. */
bool atgm336h_alive(void);

/** Número de pulsos PPS recibidos desde el arranque. */
uint32_t atgm336h_pps_count(void);

#endif /* ATGM336H_H */
