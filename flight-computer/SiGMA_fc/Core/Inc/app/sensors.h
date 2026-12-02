/**
 * - Junta todos los sensores de vuelo: BMP388 (presión, temperatura, altitud),
 *   BNO055 (pitch, roll, yaw) y GPS ATGM336H, y deja los datos en la ficha sat.
 * - Calcula la altitud respecto al suelo y la velocidad de descenso (filtrada).
 * - La presión del suelo se guarda en persist, así la altitud sigue bien tras un reinicio.
 * - Lo usan tanto bench_test como el modo vuelo de app.c.
 */
#ifndef SENSORS_H
#define SENSORS_H

#include <stdbool.h>
#include "sat_data.h"

/**
 * Arranca BMP388, BNO055 y GPS, y fija la presión del suelo (la guardada o la mide ahora).
 * Tarda ~1,5 s.
 * @return true si todos los sensores han arrancado.
 */
bool sensors_init(void);

/**
 * Lee todos los sensores y actualiza *s. Llamar cada SENSOR_PERIOD_MS.
 * @return false si ha fallado el BMP388 o el BNO055 (no tener fix GPS no es un error).
 */
bool sensors_update(sat_data_t *s);

/**
 * Mide ahora la presión del suelo (altitud = 0 m aquí) y la guarda. Lo usa el comando CAL.
 * @return true si se ha podido medir.
 */
bool sensors_calibrate_ground(void);

#endif /* SENSORS_H */
