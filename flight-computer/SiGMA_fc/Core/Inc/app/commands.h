/**
 * - Comandos desde tierra por radio, formato CMD,<TEAM_ID>,<COMANDO>,<ARG>.
 * - Se ignoran los de otro equipo (hay más equipos en 868 MHz).
 * - Cada comando aceptado deja un ACK (<COMANDO>:OK o :ERR) para la siguiente telemetría.
 * - Obligatorios: SEPARAR, PARACAIDAS, DLDLDL. De pruebas: CAL, SET_TIME, RESET_MISION,
 *   ARM, SERVO, BUZZER. Nombres y respuestas en board_config.h.
 */
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>

/**
 * Interpreta y ejecuta un mensaje recibido de tierra.
 * @return true si era un comando para nosotros (se haya podido ejecutar o no);
 *         false si no era un comando o era de otro equipo.
 */
bool commands_handle(const char *msg);

#endif /* COMMANDS_H */
