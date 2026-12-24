/**
 * - Ficha compartida con todo el estado actual del satélite ("sat", creada en app.c).
 * - La escriben sensors, battery, flight_fsm, ias y commands; la leen telemetry, logger, ias y flight_fsm.
 * - Los campos de telemetría siguen el orden del apartado 2.4.
 */
#ifndef SAT_DATA_H
#define SAT_DATA_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    /* Telemetría (orden de la sección 2.4) */
    uint32_t packet_number;     // empieza en 1; continúa tras un reinicio (persist)
    uint8_t  status;            // código oficial 0–5, lo pone flight_fsm
    char     error_code[5];     // "0000", lo pone ias
    // la hora de misión la da el RTC (time_sync)
    float    pressure_pa;
    float    altitude_m;        // 0 m en el punto de inicio
    float    descent_rate;      // m/s, positivo = bajando
    float    temperature_c;
    float    vbat;              // V
    double   gps_lat;
    double   gps_lon;
    float    gps_alt;
    float    pitch, roll, yaw;  // grados

    /* Datos internos (no van en el paquete) */
    float    gyro_dps;          // velocidad de giro total (°/s); NAN si falla la lectura
    bool     gps_fix;
    uint8_t  gps_sats;          // satélites GPS en uso
    bool     separated;
    bool     emergency_chute;

    /* Filtros de Kalman en paralelo (para comparar; todavía no deciden nada) */
    float    kalman_altitude_m;        // solo barómetro
    float    kalman_descent_rate;      // m/s, positivo = bajando
    float    kalman_acc_altitude_m;    // barómetro + acelerómetro
    float    kalman_acc_descent_rate;
} sat_data_t;

extern sat_data_t sat;   // "existe una ficha llamada sat en algún .c"

#endif /* SAT_DATA_H */
