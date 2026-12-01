/**
 * - Conecta o corta la alimentación de los servos con PB10 (CORTE_SERVOS).
 * - Sirve para ahorrar batería y que no tiemblen cuando no se usan.
 * - Dar corriente solo después de servo_init() y de poner un ángulo.
 */
#ifndef SERVO_POWER_H
#define SERVO_POWER_H

void servo_power_on(void);   // da corriente a los servos
void servo_power_off(void);  // corta la corriente de los servos

#endif /* SERVO_POWER_H */
