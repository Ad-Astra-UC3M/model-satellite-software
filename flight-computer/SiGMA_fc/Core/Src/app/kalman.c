/* Filtro de Kalman 1D: estado = [altitud, velocidad], medida = altitud. */

#include "kalman.h"
#include <math.h>   // isfinite

void kalman_reset(kalman_t *k)
{
    k->altitude_m  = 0.0f;
    k->velocity_ms = 0.0f;
    k->p00 = 0.0f;
    k->p01 = 0.0f;
    k->p11 = 0.0f;
    k->started = false;
}

/**
 * Un paso del filtro.
 * @param accel aceleración vertical que se supone en la predicción (m/s², arriba +)
 * @param accel_std cuánto se puede equivocar esa aceleración (m/s²)
 */
static void step(kalman_t *k, float altitude_m, float accel, float accel_std, float dt)
{
    const float r = KALMAN_ALT_STD_M * KALMAN_ALT_STD_M;   // varianza de la medida
    const float q = accel_std * accel_std;                 // varianza de la aceleración

    if (!isfinite(altitude_m)) return;

    // Primera medida: la altitud es la medida y la velocidad aún no se sabe
    if (!k->started) {
        k->altitude_m  = altitude_m;
        k->velocity_ms = 0.0f;
        k->p00 = r;
        k->p01 = 0.0f;
        k->p11 = KALMAN_INIT_VEL_STD * KALMAN_INIT_VEL_STD;
        k->started = true;
        return;
    }

    if (!(dt > 0.0f) || !isfinite(dt)) return;

    // --- Predicción: dónde debería estar tras dt segundos ---
    float dt2 = dt * dt;
    float alt = k->altitude_m + k->velocity_ms * dt + 0.5f * accel * dt2;
    float vel = k->velocity_ms + accel * dt;
    float p00 = k->p00 + 2.0f * dt * k->p01 + dt2 * k->p11 + 0.25f * dt2 * dt2 * q;
    float p01 = k->p01 + dt * k->p11 + 0.5f * dt2 * dt * q;
    float p11 = k->p11 + dt2 * q;

    // --- Corrección: acercar la predicción a la medida según en cuál se confía más ---
    float s  = p00 + r;
    float k0 = p00 / s;              // ganancia para la altitud
    float k1 = p01 / s;              // ganancia para la velocidad
    float error = altitude_m - alt;

    k->altitude_m   = alt + k0 * error;
    k->velocity_ms  = vel + k1 * error;
    k->p00 = (1.0f - k0) * p00;
    k->p01 = (1.0f - k0) * p01;
    k->p11 = p11 - k1 * p01;
}

void kalman_update(kalman_t *k, float altitude_m, float dt)
{
    // Sin acelerómetro: se supone velocidad constante, con mucho margen de error
    step(k, altitude_m, 0.0f, KALMAN_ACCEL_STD, dt);
}

void kalman_update_accel(kalman_t *k, float altitude_m, float accel_up_ms2, float dt)
{
    if (!isfinite(accel_up_ms2) || fabsf(accel_up_ms2) > KALMAN_ACCEL_MAX) {
        kalman_update(k, altitude_m, dt);
        return;
    }
    step(k, altitude_m, accel_up_ms2, KALMAN_ACCEL_MEAS_STD, dt);
}

float kalman_descent_rate(const kalman_t *k)
{
    return -k->velocity_ms;
}
