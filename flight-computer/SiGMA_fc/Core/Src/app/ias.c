/*PARA MANDAR SEÑALES DE ERROR*/

#include "ias.h"
#include "board_config.h"
#include <stdio.h>

void ias_update(sat_data_t *s)
{
    // 1. Velocidad de descenso fuera de PAYLOAD_RATE_MIN–MAX (solo tiene sentido en el descenso de la carga útil: estado 4)
    uint8_t e1 = (s->status == 4) &&
                 (s->descent_rate < PAYLOAD_RATE_MIN || s->descent_rate > PAYLOAD_RATE_MAX);
    // 2. Sin datos de posición GPS
    uint8_t e2 = !s->gps_fix;
    // 3. Separación del contenedor no producida (bajando, ya por debajo de la altura de separación y sin separar)
    uint8_t e3 = (s->status == 2) && (s->altitude_m < SEPARATION_ALT_M) && !s->separated;
    // 4. Paracaídas de emergencia activado
    uint8_t e4 = s->emergency_chute;

    // Texto de 4 caracteres, p. ej. "0100"
    snprintf(s->error_code, sizeof(s->error_code), "%u%u%u%u", e1, e2, e3, e4);
}
