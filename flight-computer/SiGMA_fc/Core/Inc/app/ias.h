/**
 * - Calcula el código de error de 4 cifras de la telemetría (sección 2.2).
 * - Cifras: descenso fuera de 8–10 m/s · sin GPS · sin separación · paracaídas de emergencia.
 * - Lee varios campos de sat y escribe sat->error_code (p. ej. "0100").
 * - El error de velocidad solo cuenta en el descenso de la carga útil (estado 4) y el de
 *   separación solo si ya está por debajo de SEPARATION_ALT_M sin haber separado.
 */
#ifndef IAS_H
#define IAS_H

#include "sat_data.h"

/** Calcula el código de error de 4 dígitos (sección 2.2) y lo guarda en s->error_code. */
void ias_update(sat_data_t *s);

#endif /* IAS_H */
