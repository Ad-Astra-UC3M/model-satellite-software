/**
 * - IMU BNO055 por I2C1 (dirección 0x28 o 0x29, se detecta sola); reset en PA8 (IMU_RST).
 * - Funciona en modo NDOF: el propio chip fusiona acelerómetro, giroscopio y
 *   magnetómetro y da la orientación ya calculada (pitch, roll, yaw en grados).
 * - Necesita calibrarse moviéndolo un poco; el estado se ve con bno055_calibration().
 * - Los ejes son los del chip: si va girado en el satélite, pitch/roll pueden salir
 *   intercambiados o con el signo cambiado (se corrige con el registro AXIS_MAP).
 */
#ifndef BNO055_H
#define BNO055_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Resetea el sensor, lo detecta y lo pone en modo NDOF.
 * Tarda ~1 s (el BNO055 necesita ~650 ms para arrancar).
 * @return true si el sensor responde y se ha configurado bien.
 */
bool bno055_init(void);

/**
 * Lee la orientación en grados.
 * @return true si la lectura ha ido bien (si falla, no se toca nada).
 */
bool bno055_read(float *pitch, float *roll, float *yaw);

/**
 * Lee cuánto está girando el sensor: módulo de la velocidad angular en los 3 ejes (°/s).
 * @return false si falla la lectura (no se toca *rate_dps).
 */
bool bno055_read_gyro(float *rate_dps);

/**
 * Lee la aceleración vertical en ejes de tierra, sin gravedad (m/s², positivo = hacia arriba).
 * Proyecta la aceleración lineal sobre el vector de gravedad, así que vale aunque esté inclinado.
 * El signo hay que comprobarlo en banco: al levantar la placa de golpe debe salir positivo.
 * @return false si falla la lectura o la fusión aún no da gravedad (no se toca *accel_up_ms2).
 */
bool bno055_read_vertical_accel(float *accel_up_ms2);

/**
 * Estado de calibración de cada parte, de 0 (sin calibrar) a 3 (calibrado).
 * @return true si la lectura ha ido bien.
 */
bool bno055_calibration(uint8_t *sys, uint8_t *gyro, uint8_t *accel, uint8_t *mag);

#endif /* BNO055_H */
