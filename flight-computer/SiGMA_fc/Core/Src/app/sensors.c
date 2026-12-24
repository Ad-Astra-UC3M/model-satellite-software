#include "sensors.h"
#include "board_config.h"
#include "persist.h"
#include "bmp388.h"
#include "bno055.h"
#include "atgm336h.h"
#include "kalman.h"
#include "stm32f4xx_hal.h"   // HAL_GetTick, HAL_Delay
#include <math.h>            // NAN

static float    ground_pa = 0.0f;     // presión del suelo (Pa) = altitud 0 m
static float    last_alt = 0.0f;      // altitud de la lectura anterior
static uint32_t last_tick = 0;        // cuándo fue la lectura anterior
static bool     first_reading = true; // la primera vez no hay con qué comparar
static kalman_t kf_baro;              // filtro solo con barómetro
static kalman_t kf_accel;             // filtro con barómetro + acelerómetro


bool sensors_init(void)
{
    bool ok = true;

    // Ojo: esta parte retrasa el arranque ~1,5 s (BNO055 ~1 s + medir la presión del suelo)
    if (!bmp388_init())   ok = false;
    if (!bno055_init())   ok = false;
    if (!atgm336h_init()) ok = false;

    // Referencia de altitud: la guardada si venimos de un reinicio; si no, medirla ahora
    ground_pa = persist_get_ground_pressure();
    if (ground_pa <= 0.0f) {
        if (!sensors_calibrate_ground()) ok = false;
    }
    return ok;
}

bool sensors_calibrate_ground(void)
{
    float sum = 0.0f, p, t;
    for (int i = 0; i < GROUND_PRESSURE_SAMPLES; i++) {
        HAL_Delay(25);                     // el BMP388 da una medida nueva cada 20 ms
        if (!bmp388_read(&p, &t)) return false;
        sum += p;
    }
    ground_pa = sum / GROUND_PRESSURE_SAMPLES;
    persist_set_ground_pressure(ground_pa);
    first_reading = true;                  // la altitud "salta" a 0: no calcular velocidad con el salto
    return true;
}

bool sensors_update(sat_data_t *s)
{
    bool ok = true;
    uint32_t now = HAL_GetTick();

    // --- Barómetro: presión, temperatura, altitud y velocidad de descenso ---
    if (bmp388_read(&s->pressure_pa, &s->temperature_c)) {
        s->altitude_m = bmp388_altitude_m(s->pressure_pa, ground_pa);

        if (first_reading) {
            last_alt = s->altitude_m;
            last_tick = now;
            first_reading = false;
            kalman_reset(&kf_baro);        // arranque o CAL: los filtros empiezan de cero
            kalman_reset(&kf_accel);
        }
        float dt = (now - last_tick) / 1000.0f;   // segundos desde la lectura anterior
        if (dt > 0.0f) {
            float rate = (last_alt - s->altitude_m) / dt;   // positivo = bajando
            s->descent_rate += DESCENT_RATE_ALPHA * (rate - s->descent_rate);
        }
        last_alt = s->altitude_m;
        last_tick = now;

        // Kalman en paralelo: descent_rate (arriba) sigue siendo la que decide el vuelo
        float accel_up;
        if (!bno055_read_vertical_accel(&accel_up)) accel_up = NAN;   // solo barómetro
        kalman_update(&kf_baro, s->altitude_m, dt);
        kalman_update_accel(&kf_accel, s->altitude_m, accel_up, dt);
        s->kalman_altitude_m       = kf_baro.altitude_m;
        s->kalman_descent_rate     = kalman_descent_rate(&kf_baro);
        s->kalman_acc_altitude_m   = kf_accel.altitude_m;
        s->kalman_acc_descent_rate = kalman_descent_rate(&kf_accel);
    } else {
        ok = false;
    }

    // --- IMU: orientación ---
    if (!bno055_read(&s->pitch, &s->roll, &s->yaw)) ok = false;

    // --- IMU: velocidad de giro (decide cuándo abrir los brazos) ---
    if (!bno055_read_gyro(&s->gyro_dps)) {
        s->gyro_dps = NAN;             // sin dato no se puede dar por estable
        ok = false;
    }

    // --- GPS ---
    atgm336h_update();
    nmea_data_t gps;
    s->gps_fix  = atgm336h_get(&gps);
    s->gps_sats = gps.satellites;
    if (s->gps_fix) {
        s->gps_lat = gps.lat;
        s->gps_lon = gps.lon;
        s->gps_alt = gps.alt_m;
    }

    return ok;
}
