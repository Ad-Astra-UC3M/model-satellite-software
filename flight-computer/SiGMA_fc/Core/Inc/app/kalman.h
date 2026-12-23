/**
 * - Filtro de Kalman de altitud y velocidad vertical a partir del barómetro.
 * - Dos variantes: kalman_update() usa solo el barómetro (la aceleración se trata como
 *   ruido); kalman_update_accel() usa además la aceleración vertical en la predicción.
 *   Para compararlas, usar un kalman_t distinto para cada una.
 * - No depende de la HAL: se puede compilar y probar en el PC.
 * - Funciona en paralelo: todavía no decide nada del vuelo. La regla del paracaídas de
 *   emergencia sigue usando sat.descent_rate (filtro corto de sensors.c).
 * - Uso: kalman_reset() al arrancar y tras calibrar el suelo; kalman_update() con cada
 *   medida válida del BMP388.
 */
#ifndef KALMAN_H
#define KALMAN_H

#include <stdbool.h>

/* AJUSTAR con datos reales del sensor y de vuelo */
#define KALMAN_ALT_STD_M     0.3f    // ruido de la altitud del barómetro (desviación típica, m)
#define KALMAN_ACCEL_STD     3.0f    // cuánto puede cambiar la velocidad (m/s²; más alto = más rápido y más ruidoso)
#define KALMAN_INIT_VEL_STD 10.0f    // incertidumbre de la velocidad al empezar (m/s)
#define KALMAN_ACCEL_MEAS_STD 1.0f   // error de la aceleración medida (m/s²), solo variante con acelerómetro
#define KALMAN_ACCEL_MAX     35.0f   // por encima de esto se da por saturado el sensor (±4 g = 39 m/s²)

/** Estado del filtro. Inicializar siempre con kalman_reset(). */
typedef struct {
    float altitude_m;        // altitud estimada (m)
    float velocity_ms;       // velocidad vertical estimada (m/s), positivo = subiendo
    float p00, p01, p11;     // covarianza del error (matriz 2x2 simétrica)
    bool  started;           // false hasta recibir la primera medida
} kalman_t;

/** Olvida todo: la siguiente medida vuelve a arrancar el filtro. */
void kalman_reset(kalman_t *k);

/**
 * Procesa una medida de altitud.
 * @param altitude_m altitud medida (m)
 * @param dt segundos desde la medida anterior (se ignora en la primera)
 * Las medidas no finitas, o con dt <= 0 después de la primera, se descartan.
 */
void kalman_update(kalman_t *k, float altitude_m, float dt);

/**
 * Igual que kalman_update(), pero la predicción usa la aceleración medida.
 * @param accel_up_ms2 aceleración vertical en ejes de tierra, SIN gravedad (m/s²),
 *                     positivo = hacia arriba. En reposo debe valer 0.
 * Si no es finita o supera KALMAN_ACCEL_MAX, ese paso se hace solo con el barómetro.
 * Un error constante (sesgo) en la aceleración se traslada a la velocidad estimada.
 */
void kalman_update_accel(kalman_t *k, float altitude_m, float accel_up_ms2, float dt);

/** Velocidad de descenso (m/s) con el mismo signo que sat.descent_rate: positivo = bajando. */
float kalman_descent_rate(const kalman_t *k);

#endif /* KALMAN_H */
