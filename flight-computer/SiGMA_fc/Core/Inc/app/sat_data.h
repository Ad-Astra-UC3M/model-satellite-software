/**
 * - Ficha compartida con todo el estado actual del satélite ("sat", creada en app.c).
 * - La escriben los sensores, flight_fsm e ias; la leen telemetry, logger e ias.
 * - Los campos de telemetría siguen el orden del apartado 2.4.
 */
#ifndef SAT_DATA_H
#define SAT_DATA_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    /* Telemetría (orden de la sección 2.4) */
    uint32_t packet_number;
    uint8_t  status;            // 0–5, lo pone flight_fsm
    char     error_code[5];     // "0000", lo pone ias
    // la hora de misión la da el RTC (time_sync)
    float    pressure_pa;
    float    altitude_m;        // 0 m en el punto de inicio
    float    descent_rate;      // m/s
    float    temperature_c;
    float    vbat;              // V
    double   gps_lat;
    double   gps_lon;
    float    gps_alt;
    float    pitch, roll, yaw;  // grados

    /* Datos internos (no van en el paquete) */
    bool     gps_fix;
    bool     separated;
    bool     emergency_chute;
} sat_data_t;

extern sat_data_t sat;   // "existe una ficha llamada sat en algún .c"

#endif /* SAT_DATA_H */
