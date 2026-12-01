/**
 * - 3 servos controlados por PWM con TIM3 (50 Hz, 1 cuenta = 1 µs).
 * - El ángulo se convierte en un pulso entre SERVO_PULSE_MIN_US (0°) y SERVO_PULSE_MAX_US (180°).
 * - Al arrancar: servo_init() → poner ángulo → servo_power_on(), para que no den un salto.
 */
#ifndef SERVO_H          // ┐ Protección: evita que este archivo se lea dos veces
#define SERVO_H          // ┘ (aquí es obligatoria porque definimos un tipo: servo_id_t)

#include <stdbool.h>     // para "bool" (true/false)

typedef enum {
    SERVO_SEPARATION = 0,   // MG90S,  PB0 (TIM3_CH3)
    SERVO_PARACHUTE,        // MG996R, PB1 (TIM3_CH4)
    SERVO_ARMS,             // MG996R, PB5 (TIM3_CH2)
    SERVO_COUNT
} servo_id_t;

/**
 * Arranca el PWM de los 3 servos (CubeMX lo configura pero no lo arranca).
 * @return true si todo ha ido bien.
 */
bool servo_init(void);

/**
 * Mueve un servo al ángulo pedido.
 * @param id         Qué servo (SERVO_SEPARATION, SERVO_PARACHUTE, SERVO_ARMS).
 * @param angle_deg  Ángulo en grados; se limita a 0–180.
 */
void servo_set_angle(servo_id_t id, float angle_deg);

#endif /* SERVO_H */
