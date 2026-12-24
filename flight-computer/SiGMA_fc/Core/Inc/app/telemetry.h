/**
 * - Paquete de telemetría a 1 Hz: se envía por radio y se escribe en la SD a la vez (req. 19).
 * - Formato (apartado 2.4), campos separados por comas:
 *   <PACKET NUMBER>, <SATELLITE STATUS>, <ERROR CODE>, <MISSION TIME>, <PRESSURE>,
 *   <ALTITUDE>, <DESCENT RATE>, <TEMP>, <BATTERY VOLTAGE>, <GPS LATITUDE>,
 *   <GPS LONGITUDE>, <GPS ALTITUDE>, <PITCH>, <ROLL>, <YAW>, <TEAM NUMBER>
 * - Al paquete de RADIO se le añaden las estimaciones de Kalman
 *   (",KF=alt;descenso;alt_acc;descenso_acc") y, si hay un ACK de comando pendiente,
 *   ",ACK=<COMANDO>:OK"; la línea de la SD se queda con las columnas oficiales.
 */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdbool.h>
#include <stddef.h>
#include "sat_data.h"

/**
 * Monta el paquete en texto (sin salto de línea).
 * @return número de caracteres escritos (como snprintf).
 */
int telemetry_build(const sat_data_t *s, char *out, size_t size);

/**
 * Suma 1 al número de paquete (y lo guarda en persist), monta el paquete,
 * lo escribe en la SD y lo envía por radio.
 * @return true si la SD y la radio han ido bien.
 */
bool telemetry_send(sat_data_t *s);

/** Deja un ACK ("SEPARAR:OK") para añadirlo a la siguiente telemetría de radio. */
void telemetry_set_ack(const char *ack);

#endif /* TELEMETRY_H */
