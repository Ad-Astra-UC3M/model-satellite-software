#include "servo.h"
#include "board_config.h"
#include "tim.h"
#include "servo_power.h"

/* TIM3 está configurado en CubeMX para que cada cuenta dure 1 µs
 * y el periodo sea de 20 ms (50 Hz). Por eso, en este archivo,
 * "microsegundos de pulso" y "cuentas del timer" son el mismo número. */

bool servo_init(void)
{
    // CubeMX configura el TIM3 pero NO lo arranca: hay que arrancar cada canal.
    // Si alguno falla, devolvemos false para que quien llame se entere.
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK) return false; // PB5
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK) return false; // PB0
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4) != HAL_OK) return false; // PB1
    servo_power_off();   // sin señal en los pines hasta que se dé corriente
    return true;
}

void servo_set_angle(servo_id_t id, float angle_deg)
{
    // 1. Limitar el ángulo a 0–180 grados
    if (angle_deg < 0.0f)   angle_deg = 0.0f;
    if (angle_deg > 180.0f) angle_deg = 180.0f;

    // 2. Ángulo → ancho de pulso en µs (regla de tres entre MIN y MAX)
    //    0°   → SERVO_PULSE_MIN_US
    //    180° → SERVO_PULSE_MAX_US
    uint32_t pulse_us = SERVO_PULSE_MIN_US
                      + (uint32_t)(angle_deg / 180.0f * (SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US));

    // 3. Aplicar el pulso al canal de ese servo (1 µs = 1 cuenta)
    switch (id) {
        case SERVO_SEPARATION:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse_us); // PB0
            break;
        case SERVO_PARACHUTE:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, pulse_us); // PB1
            break;
        case SERVO_ARMS:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, pulse_us); // PB5
            break;
        default:
            // ID de servo no válido: no hacemos nada
            break;
    }
}
