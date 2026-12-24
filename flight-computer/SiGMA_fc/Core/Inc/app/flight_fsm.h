/**
 * - Máquina de estados del vuelo real: decide en qué fase está el satélite y mueve los servos.
 * - Estados internos (0–7) y código oficial que va en la telemetría (0–5):
 *       0 Pre-vuelo, 1 Armado         → 0 Listo para el vuelo (1 Ascenso si ya está subiendo)
 *       2 Liberación, 3 Descenso conj.→ 2 Descenso del satélite modelo
 *       4 Separación                  → 3 Liberación
 *       5 Paracaídas, 6 Brazos        → 4 Descenso de la carga útil
 *       7 Aterrizaje                  → 5 Recuperación
 * - El estado y lo que ya se ha hecho (separado, paracaídas, brazos) se guardan en
 *   persist: tras un reinicio continúa donde estaba y los servos vuelven a su sitio.
 * - Umbrales (alturas, tiempos, velocidades) en board_config.h.
 */
#ifndef FLIGHT_FSM_H
#define FLIGHT_FSM_H

#include <stdbool.h>
#include <stdint.h>
#include "sat_data.h"

/** Estados internos. */
typedef enum {
    FSM_PREFLIGHT = 0,     // en tierra, sin armar
    FSM_ARMED,             // armado (al encender o ARM): esperando lanzamiento y apogeo
    FSM_RELEASE,           // liberado del cohete (apogeo detectado)
    FSM_JOINT_DESCENT,     // bajando contenedor + carga útil juntos
    FSM_SEPARATION,        // separando la carga útil (SRV1)
    FSM_PARACHUTE,         // carga útil bajando con paracaídas
    FSM_ARMS,              // brazos abiertos (SRV3)
    FSM_LANDED             // en el suelo: baliza
} fsm_state_t;

/** Restaura el estado guardado y coloca los servos según él. Llamar una vez, después de servo_init(). */
void flight_fsm_init(void);

/** Avanza la máquina de estados con los últimos datos. Llamar cada SENSOR_PERIOD_MS. */
void flight_fsm_update(sat_data_t *s);

/** Estado interno actual. */
fsm_state_t flight_fsm_state(void);

/** Código oficial de estado (0–5) para la telemetría. */
uint8_t flight_fsm_official_status(void);

/** Comando ARM: de Pre-vuelo a Armado. @return false si no estaba en Pre-vuelo. */
bool flight_fsm_arm(void);

/** Separa la carga útil (automático o comando SEPARAR). Funciona en cualquier estado, también en tierra. */
void flight_fsm_separate(void);

/** Abre el paracaídas de emergencia (automático o comando PARACAIDAS): SRV2 + bit 4 del código de error. */
void flight_fsm_emergency_chute(void);

/** Comando RESET_MISION: cierra los servos y borra lo hecho. En estado oficial 0 o aterrizado. @return false en vuelo. */
bool flight_fsm_reset(void);

#endif /* FLIGHT_FSM_H */
