/*PARA MANDAR SEÑALES DE ERROR*/

#include "ias.h"
#include <stdio.h>

void ias_update(sat_data_t *sat)
{
    // 1. Velocidad de descenso fuera de 8–10 m/s
    uint8_t e1 = (sat->descent_rate < 8.0f || sat->descent_rate > 10.0f);
    // 2. Sin datos de posición GPS
    uint8_t e2 = !sat->gps_fix;
    // 3. Separación del contenedor no producida
    uint8_t e3 = !sat->separated;
    // 4. Paracaídas de emergencia activado
    uint8_t e4 = sat->emergency_chute;

    // Texto de 4 caracteres, p. ej. "0100"
    snprintf(sat->error_code, sizeof(sat->error_code), "%u%u%u%u", e1, e2, e3, e4);
}