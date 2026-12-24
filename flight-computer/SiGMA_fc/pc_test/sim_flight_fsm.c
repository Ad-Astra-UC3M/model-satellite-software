/**
 * Simulación en PC de la máquina de estados de vuelo (flight_fsm.c), perfil "prueba del edificio".
 *
 * - Compila el flight_fsm.c REAL del firmware, no una copia. Lo único falso es lo que
 *   toca el hardware: el reloj, los servos y la memoria persist.
 * - Altitudes inventadas: sube a 50 m, se lanza el contenedor, baja con paracaídas,
 *   separa, abre paracaídas y brazos, y aterriza.
 * - Uso:  sim_flight_fsm [ruido_m]     (ruido_m = ruido del barómetro en metros, p. ej. 0.1)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "flight_fsm.h"
#include "board_config.h"
#include "persist.h"
#include "servo.h"
#include "servo_power.h"
#include "stm32f4xx_hal.h"

/* ================= PARTE FALSA (sustituye al hardware) ================= */

sat_data_t sat;                       // la ficha compartida (en el firmware real está en app.c)

static uint32_t fake_ms = 0;          // reloj inventado, en milisegundos
uint32_t HAL_GetTick(void) { return fake_ms; }

static float servo_deg[SERVO_COUNT] = { -1.0f, -1.0f, -1.0f };   // -1 = aún no movido
static bool  servo_power = true;
static const char *servo_name[SERVO_COUNT] = { "SRV1 separacion", "SRV2 paracaidas", "SRV3 brazos" };

void servo_set_angle(servo_id_t id, float angle_deg)
{
    if (servo_deg[id] != angle_deg)   // solo avisamos cuando cambia
        printf("  [%6.2f s]  >>> %s -> %.0f grados\n", fake_ms / 1000.0f, servo_name[id], angle_deg);
    servo_deg[id] = angle_deg;
}
void servo_power_on(void)
{
    servo_power = true;
}
void servo_power_off(void)
{
    if (servo_power) printf("  [%6.2f s]  >>> servos sin corriente (PB10)\n", fake_ms / 1000.0f);
    servo_power = false;
}

static uint8_t saved_state = 0, saved_flags = 0;   // "registros de backup" en memoria normal
void persist_get_fsm(uint8_t *state, uint8_t *flags) { *state = saved_state; *flags = saved_flags; }
void persist_set_fsm(uint8_t state, uint8_t flags)   { saved_state = state; saved_flags = flags; }

/* ================= ENTORNO INVENTADO ================= */

static const char *state_name(fsm_state_t s)
{
    static const char *n[] = { "PREFLIGHT", "ARMED", "RELEASE", "JOINT_DESCENT",
                               "SEPARATION", "PARACHUTE", "ARMS", "LANDED" };
    return n[s];
}

/* Ruido pseudoaleatorio sencillo entre -1 y 1 (siempre la misma secuencia: repetible) */
static float noise(void)
{
    static uint32_t x = 12345;
    x = x * 1664525u + 1013904223u;
    return ((x >> 8) & 0xFFFF) / 32768.0f - 1.0f;
}

/* Perfil del edificio (tiempos de la simulación) */
#define T_ARM_MS        1000    // se arma el satélite en el suelo
#define T_CLIMB_MS      2000    // empieza a subir por las escaleras
#define BUILDING_M      50.0f   // altura de la azotea
#define CLIMB_RATE      2.0f    // m/s subiendo
#define ROOF_WAIT_MS    3000    // se queda en la azotea antes de tirarlo
#define JOINT_FALL      3.0f    // m/s: contenedor + carga con el paracaídas del contenedor
#define PAYLOAD_FALL    2.0f    // m/s: carga útil sola con su paracaídas (1-3 m/s en el prototipo)
#define STEP_MS         SENSOR_PERIOD_MS

int main(int argc, char **argv)
{
    float noise_m = (argc > 1) ? (float)atof(argv[1]) : 0.0f;
    float true_alt = 0.0f;
    uint32_t t_throw = T_CLIMB_MS + (uint32_t)(BUILDING_M / CLIMB_RATE * 1000.0f) + ROOF_WAIT_MS;

    printf("=== Simulacion flight_fsm (perfil edificio %.0f m, ruido %.2f m) ===\n", BUILDING_M, noise_m);
    printf("Umbrales: subida>%.0f m, apogeo>%.0f m y baja %.0f m, separa a %.0f m, aterriza<%.0f m\n\n",
           ASCENT_DETECT_ALT_M, MIN_APOGEE_ALT_M, APOGEE_DROP_M, SEPARATION_ALT_M, LANDED_ALT_M);

    flight_fsm_init();                      // como al arrancar la placa

    fsm_state_t last_state = (fsm_state_t)99;
    uint8_t last_status = 99;
    int order[16], n_order = 0;             // estados por los que pasa, en orden
    float last_alt = 0.0f;
    uint32_t landed_at = 0;
    uint32_t t_sep = 0;                      // instante de la separación (para el giro inventado)

    for (fake_ms = 0; fake_ms <= 120000; fake_ms += STEP_MS) {
        /* 1) Física inventada: dónde está el satélite de verdad */
        float dt = STEP_MS / 1000.0f;
        if (fake_ms < T_CLIMB_MS) {
            /* en el suelo */
        } else if (fake_ms < t_throw) {
            true_alt += CLIMB_RATE * dt;                    // subiendo por las escaleras
            if (true_alt > BUILDING_M) true_alt = BUILDING_M;
        } else {
            true_alt -= (sat.separated ? PAYLOAD_FALL : JOINT_FALL) * dt;   // cayendo
            if (true_alt < 0.0f) true_alt = 0.0f;
        }

        /* 2) Lo que "mediría" el barómetro (+ ruido) y la velocidad filtrada, igual que sensors.c */
        sat.altitude_m = true_alt + noise_m * noise();
        float rate = (last_alt - sat.altitude_m) / dt;      // positivo = bajando
        sat.descent_rate += DESCENT_RATE_ALPHA * (rate - sat.descent_rate);
        last_alt = sat.altitude_m;

        /* Giroscopio inventado: casi quieto, y tras separar gira y se va amortiguando */
        if (sat.separated && t_sep == 0) t_sep = fake_ms;
        sat.gyro_dps = sat.separated ? 90.0f * expf(-(float)(fake_ms - t_sep) / 1000.0f) : 5.0f;

        /* 3) Comando ARM desde tierra */
        if (fake_ms == T_ARM_MS) {
            printf("  [%6.2f s]  Comando ARM -> %s\n", fake_ms / 1000.0f,
                   flight_fsm_arm() ? "aceptado" : "rechazado");
        }

        /* 4) El super loop llama a esto cada 50 ms */
        flight_fsm_update(&sat);

        /* 5) Avisar de cada cambio de estado / código oficial */
        fsm_state_t st = flight_fsm_state();
        if (st != last_state || sat.status != last_status) {
            printf("[%6.2f s]  alt=%5.1f m  vel=%5.1f m/s  estado=%-13s codigo oficial=%u\n",
                   fake_ms / 1000.0f, sat.altitude_m, sat.descent_rate, state_name(st), sat.status);
            if (st != last_state) order[n_order++] = (int)st;
            last_state = st; last_status = sat.status;
        }
        if (st == FSM_LANDED && landed_at == 0) landed_at = fake_ms;
        if (landed_at && fake_ms > landed_at + 1000) break;
    }

    /* ================= COMPROBACIONES ================= */
    printf("\n=== Comprobaciones ===\n");
    const int expected[] = { FSM_PREFLIGHT, FSM_ARMED, FSM_RELEASE, FSM_JOINT_DESCENT,
                             FSM_SEPARATION, FSM_PARACHUTE, FSM_ARMS, FSM_LANDED };
    int ok = 1, pass;

    pass = (n_order == 8) && (memcmp(order, expected, sizeof(expected)) == 0);
    printf("%s  Pasa por los 8 estados en orden\n", pass ? "OK  " : "FALLO"); ok &= pass;

    pass = (servo_deg[SERVO_SEPARATION] == SEP_RELEASED_DEG);
    printf("%s  SRV1 separacion abierto al final\n", pass ? "OK  " : "FALLO"); ok &= pass;

    pass = (servo_deg[SERVO_PARACHUTE] == PARA_OPEN_DEG);
    printf("%s  SRV2 paracaidas abierto al final\n", pass ? "OK  " : "FALLO"); ok &= pass;

    pass = (servo_deg[SERVO_ARMS] == ARMS_OPEN_DEG);
    printf("%s  SRV3 brazos abiertos al final\n", pass ? "OK  " : "FALLO"); ok &= pass;

    pass = !servo_power;
    printf("%s  Servos sin corriente tras aterrizar\n", pass ? "OK  " : "FALLO"); ok &= pass;

    printf("\n%s\n", ok ? "RESULTADO: TODO CORRECTO" : "RESULTADO: HAY FALLOS (mira arriba)");
    return ok ? 0 : 1;
}
