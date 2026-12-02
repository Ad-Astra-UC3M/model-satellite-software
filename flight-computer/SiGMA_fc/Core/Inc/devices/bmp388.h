/**
 * - Barómetro BMP388 por I2C1 (dirección 0x76 o 0x77, se detecta sola).
 * - Da presión (Pa) y temperatura (°C), ya compensadas con la calibración de fábrica.
 * - Funciona en modo continuo a 50 Hz con filtro IIR para quitar ruido.
 * - La altitud se calcula respecto a una presión de referencia (la del suelo al arrancar).
 */
#ifndef BMP388_H
#define BMP388_H

#include <stdbool.h>

/**
 * Detecta el sensor, lee su calibración y lo pone a medir.
 * @return true si el sensor responde y se ha configurado bien.
 */
bool bmp388_init(void);

/**
 * Lee la última medida.
 * @param pressure_pa    Dónde se guarda la presión en Pa.
 * @param temperature_c  Dónde se guarda la temperatura en °C.
 * @return true si la lectura ha ido bien (si falla, no se toca nada).
 */
bool bmp388_read(float *pressure_pa, float *temperature_c);

/** Altitud en m respecto a la presión de referencia ground_pa (fórmula barométrica). */
float bmp388_altitude_m(float pressure_pa, float ground_pa);

#endif /* BMP388_H */
