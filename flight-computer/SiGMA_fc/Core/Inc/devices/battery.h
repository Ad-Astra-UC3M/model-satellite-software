/**
 * - Mide la batería LiPo 2S (6,6–8,4 V) por PA1 (ADC1, canal 1).
 * - Un divisor 22k/10k reduce la tensión entre 3,2 para no pasar de 3,3 V en el pin.
 * - Hace la media de VBAT_NUM_SAMPLES lecturas para quitar ruido.
 * - Constantes en board_config.h.
 */
#ifndef BATTERY_H        // ┐ Protección: "si ya has leído esta carta,
#define BATTERY_H        // ┘  no la leas otra vez". Siempre igual, solo cambia el nombre.

#include <stdbool.h>     // Para poder usar la palabra "bool" (true/false)
#include <stdint.h>

/**
 * Mide la tensión de la batería.
 * @param voltage  Dónde se guarda el resultado en V (no se toca si falla).
 * @return true si la medida ha ido bien.
 */
bool battery_read(float *voltage);

/** true si la tensión está por debajo de VBAT_LOW_THRESHOLD_V. */
bool battery_is_low(float voltage);

/** Porcentaje de carga (0–100), lineal entre VBAT_EMPTY_V y VBAT_FULL_V. */
uint8_t battery_percent(float voltage);

#endif                   // Fin de la protección
