/* Lógica de vuelo de la misión real (no se usa en la prueba en banco, salvo los comandos). */

#include "flight_fsm.h"
#include "board_config.h"
#include "persist.h"
#include "servo.h"
#include "servo_power.h"
#include "stm32f4xx_hal.h"   // HAL_GetTick
#include <math.h>            // fabsf

/* Banderas: lo que ya se ha hecho (se guardan en persist junto con el estado) */
#define FLAG_SEPARATED   0x01
#define FLAG_EMERGENCY   0x02
#define FLAG_ARMS_OPEN   0x04

static fsm_state_t state = FSM_PREFLIGHT;
static uint8_t     flags = 0;
static uint32_t    state_since = 0;     // cuándo se entró en el estado actual
static float       max_alt = 0.0f;      // altitud máxima vista (para detectar el apogeo)
static bool        ascent_seen = false; // ya ha empezado a subir (código oficial 1)
static uint32_t    fast_since = 0;      // desde cuándo baja demasiado rápido (0 = no)
static uint32_t    still_since = 0;     // desde cuándo parece estar quieto en el suelo (0 = no)


/* ---------- Ayudas ---------- */

static void save(void)
{
    persist_set_fsm((uint8_t)state, flags);
}

static void enter(fsm_state_t new_state)
{
    state = new_state;
    state_since = HAL_GetTick();
    save();
}

/** Pone cada servo donde le toca según las banderas. */
static void place_servos(void)
{
    servo_set_angle(SERVO_SEPARATION, (flags & FLAG_SEPARATED) ? SEP_RELEASED_DEG : SEP_LOCKED_DEG);
    servo_set_angle(SERVO_PARACHUTE,  (flags & FLAG_EMERGENCY) ? PARA_OPEN_DEG    : PARA_CLOSED_DEG);
    servo_set_angle(SERVO_ARMS,       (flags & FLAG_ARMS_OPEN) ? ARMS_OPEN_DEG    : ARMS_CLOSED_DEG);
}

/** Copia a la ficha sat lo que la telemetría e ias necesitan saber. */
static void publish(sat_data_t *s)
{
    s->status          = flight_fsm_official_status();
    s->separated       = (flags & FLAG_SEPARATED) != 0;
    s->emergency_chute = (flags & FLAG_EMERGENCY) != 0;
}

/** ¿Parece estar en el suelo? (baja, quieto y así durante LANDED_TIME_MS) */
static bool landed(const sat_data_t *s, uint32_t now)
{
    bool still = s->altitude_m < LANDED_ALT_M && fabsf(s->descent_rate) < LANDED_RATE;
    if (!still) { still_since = 0; return false; }
    if (still_since == 0) still_since = now;
    return now - still_since >= LANDED_TIME_MS;
}


/* ---------- Funciones públicas ---------- */

void flight_fsm_init(void)
{
    uint8_t st, fl;
    persist_get_fsm(&st, &fl);
    if (st > FSM_LANDED) st = FSM_PREFLIGHT;   // dato raro: empezar de cero

    state = (fsm_state_t)st;
    flags = fl;
    state_since = HAL_GetTick();
    ascent_seen = (state > FSM_ARMED);

    place_servos();      // tras un reinicio, cada servo vuelve a donde estaba
    publish(&sat);
}

void flight_fsm_update(sat_data_t *s)
{
    uint32_t now = HAL_GetTick();
    float alt = s->altitude_m;

    switch (state) {
    case FSM_PREFLIGHT:
        break;                                       // solo sale con el comando ARM

    case FSM_ARMED:
        if (alt > max_alt) max_alt = alt;
        if (alt > ASCENT_DETECT_ALT_M) ascent_seen = true;
        // Apogeo: ha subido lo suficiente y ya ha bajado APOGEE_DROP_M desde el máximo
        if (max_alt > MIN_APOGEE_ALT_M && alt < max_alt - APOGEE_DROP_M) {
            enter(FSM_RELEASE);
        }
        break;

    case FSM_RELEASE:
        if (now - state_since >= RELEASE_CONFIRM_MS) enter(FSM_JOINT_DESCENT);
        break;

    case FSM_JOINT_DESCENT:
        if (alt <= SEPARATION_ALT_M) flight_fsm_separate();   // pasa a FSM_SEPARATION
        break;

    case FSM_SEPARATION:
       if (now - state_since >= SEPARATION_CONFIRM_MS) {
            if (PARACHUTE_OPENS_IN_FSM) flight_fsm_emergency_chute();
            enter(FSM_PARACHUTE);
        }
        break;

    case FSM_PARACHUTE:
        if (now - state_since >= ARMS_DELAY_MS) {
            servo_set_angle(SERVO_ARMS, ARMS_OPEN_DEG);
            flags |= FLAG_ARMS_OPEN;
            enter(FSM_ARMS);
        } else if (landed(s, now)) {
            enter(FSM_LANDED);
        }
        break;

    case FSM_ARMS:
        if (landed(s, now)) enter(FSM_LANDED);
        break;

    case FSM_LANDED:
        servo_power_off();                           // ya no hacen falta: ahorrar batería
        break;
    }

    // Paracaídas de emergencia automático: después de separar, si baja demasiado rápido un rato
    if (EMERGENCY_AUTO_ENABLED && state >= FSM_SEPARATION && state < FSM_LANDED && !(flags & FLAG_EMERGENCY)) {
        if (s->descent_rate > EMERGENCY_DESCENT_RATE) {
            if (fast_since == 0) fast_since = now;
            if (now - fast_since >= EMERGENCY_TIME_MS) flight_fsm_emergency_chute();
        } else {
            fast_since = 0;
        }
    }

    publish(s);
}

fsm_state_t flight_fsm_state(void)
{
    return state;
}

uint8_t flight_fsm_official_status(void)
{
    switch (state) {
    case FSM_PREFLIGHT:     return 0;
    case FSM_ARMED:         return ascent_seen ? 1 : 0;
    case FSM_RELEASE:
    case FSM_JOINT_DESCENT: return 2;
    case FSM_SEPARATION:    return 3;
    case FSM_PARACHUTE:
    case FSM_ARMS:          return 4;
    case FSM_LANDED:        return 5;
    }
    return 0;
}

bool flight_fsm_arm(void)
{
    if (state != FSM_PREFLIGHT) return false;
    max_alt = 0.0f;
    ascent_seen = false;
    enter(FSM_ARMED);
    return true;
}

void flight_fsm_separate(void)
{
    servo_set_angle(SERVO_SEPARATION, SEP_RELEASED_DEG);
    flags |= FLAG_SEPARATED;

    // En vuelo (bajando) avanza el estado; en tierra (prueba de la FRR) solo mueve el servo
    if (state == FSM_RELEASE || state == FSM_JOINT_DESCENT) {
        enter(FSM_SEPARATION);
    } else {
        save();
    }
    sat.separated = true;
}

void flight_fsm_emergency_chute(void)
{
    servo_set_angle(SERVO_PARACHUTE, PARA_OPEN_DEG);
    flags |= FLAG_EMERGENCY;
    save();
    sat.emergency_chute = true;
}

bool flight_fsm_reset(void)
{
    if (state != FSM_PREFLIGHT) return false;
    flags = 0;
    place_servos();          // todo cerrado
    enter(FSM_PREFLIGHT);
    publish(&sat);
    return true;
}
