#include "telemetry.h"
#include "board_config.h"   // TEAM_NUMBER
#include "time_sync.h"
#include "persist.h"
#include "logger.h"
#include "wio_e5.h"
#include <stdio.h>
#include <string.h>

#define TELEMETRY_MAX_LEN  200
#define KALMAN_MAX_LEN      48     // ",KF=..." que se añade solo por radio

static char ack[48];              // ACK pendiente ("" = ninguno)


int telemetry_build(const sat_data_t *s, char *out, size_t size)
{
    char mission_time[24];
    time_sync_format(mission_time, sizeof(mission_time));

    return snprintf(out, size,
        "%lu,%u,%s,%s,%.1f,"
        "%.1f,%.2f,%.1f,%.2f,%.6f,"
        "%.6f,%.1f,%.1f,%.1f,%.1f,%s",
        (unsigned long)s->packet_number,
        (unsigned)s->status,
        s->error_code,
        mission_time,
        s->pressure_pa,
        s->altitude_m,
        s->descent_rate,
        s->temperature_c,
        s->vbat,
        s->gps_lat,
        s->gps_lon,
        s->gps_alt,
        s->pitch, s->roll, s->yaw,
        TEAM_NUMBER);
}

bool telemetry_send(sat_data_t *s)
{
    // 1. Número de paquete (empieza en 1) y guardarlo por si hay un reinicio
    s->packet_number++;
    persist_set_packet_number(s->packet_number);

    // 2. Montar el paquete
    char line[TELEMETRY_MAX_LEN];
    int len = telemetry_build(s, line, sizeof(line));
    if (len <= 0 || len >= (int)sizeof(line)) return false;

    // 3. SD: columnas oficiales
    bool sd_ok = logger_write_line(line);

    // 4. Radio: el mismo paquete + los filtros de Kalman + el ACK pendiente, si lo hay
    //    KF=<altitud>;<descenso> (solo barómetro);<altitud>;<descenso> (con acelerómetro)
    char radio[TELEMETRY_MAX_LEN + KALMAN_MAX_LEN + sizeof(ack) + 8];
    int n = snprintf(radio, sizeof(radio), "%s,KF=%.1f;%.2f;%.1f;%.2f", line,
                     s->kalman_altitude_m, s->kalman_descent_rate,
                     s->kalman_acc_altitude_m, s->kalman_acc_descent_rate);
    if (ack[0] != '\0') snprintf(radio + n, sizeof(radio) - (size_t)n, ",ACK=%s", ack);

    bool radio_ok = wio_e5_send(radio);
    if (radio_ok) ack[0] = '\0';        // si no sale, se reintenta en la siguiente

    return sd_ok && radio_ok;
}

void telemetry_set_ack(const char *text)
{
    strncpy(ack, text, sizeof(ack) - 1);
    ack[sizeof(ack) - 1] = '\0';
}
