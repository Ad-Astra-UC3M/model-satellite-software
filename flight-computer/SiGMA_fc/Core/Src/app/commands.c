#include "commands.h"
#include "board_config.h"
#include "sat_data.h"
#include "flight_fsm.h"
#include "sensors.h"
#include "time_sync.h"
#include "telemetry.h"
#include "persist.h"
#include "servo.h"
#include "buzzer.h"
#include "wio_e5.h"          // WIO_E5_MAX_MSG
#include <stdio.h>
#include <string.h>
#include <ctype.h>           // isdigit, isalpha, toupper


/* El comando FIN solo vale si la prueba en banco lo ha activado */
static bool finish_allowed = false;
static bool finish_requested = false;


/* ---------- Ayudas ---------- */

/** Quita espacios y saltos de línea del final. */
static void trim_end(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = '\0';
}

/** ¿Es un código Dígito-Letra-Dígito-Letra-Dígito-Letra? */
static bool valid_dldldl(const char *c)
{
    if (strlen(c) != 6) return false;
    for (int i = 0; i < 6; i++) {
        bool ok = (i % 2 == 0) ? isdigit((unsigned char)c[i]) : isalpha((unsigned char)c[i]);
        if (!ok) return false;
    }
    return true;
}


/* ---------- Cada comando ---------- */

static bool cmd_dldldl(const char *arg)
{
    if (!sat.separated || !valid_dldldl(arg)) return false;   // solo después de la separación
    for (int i = 0; i < 6; i++) sat.dldldl[i] = (char)toupper((unsigned char)arg[i]);
    sat.dldldl[6] = '\0';
    persist_set_dldldl(sat.dldldl);    // y va en la columna DLDLDL de la telemetría (SD + radio)
    return true;
}

static bool cmd_reset_mission(void)
{
    if (!flight_fsm_reset()) return false;   // solo en estado 0
    persist_new_mission();
    sat.packet_number = 0;                   // el siguiente paquete será el 1
    sat.dldldl[0] = '\0';
    return true;
}

static bool cmd_servo(const char *arg)
{
    if (flight_fsm_state() != FSM_PREFLIGHT) return false;   // solo en estado 0

    unsigned id;
    int angle;
    if (sscanf(arg, "%u %d", &id, &angle) != 2) return false;

    // SERVO 1 = SRV1 (separación), 2 = SRV2 (paracaídas), 3 = SRV3 (brazos)
    static const servo_id_t map[3] = { SERVO_SEPARATION, SERVO_PARACHUTE, SERVO_ARMS };
    if (id < 1 || id > 3 || angle < 0 || angle > 180) return false;
    servo_set_angle(map[id - 1], (float)angle);
    return true;
}

static bool cmd_buzzer(const char *arg)
{
    if (flight_fsm_state() != FSM_PREFLIGHT) return false;   // solo en estado 0
    if (strcmp(arg, "ON") == 0)  { buzzer_on();  return true; }
    if (strcmp(arg, "OFF") == 0) { buzzer_off(); return true; }
    return false;
}

static bool cmd_finish(void)
{
    if (!finish_allowed) return false;   // en la misión real no existe
    finish_requested = true;
    return true;
}

/** Ejecuta el comando. @return true = OK, false = ERR. */
static bool execute(const char *name, const char *arg)
{
    if (strcmp(name, CMD_SEPARATE) == 0)   { flight_fsm_separate(); return true; }
    if (strcmp(name, CMD_PARACHUTE) == 0)  { flight_fsm_emergency_chute(); return true; }
    if (strcmp(name, CMD_DLDLDL) == 0)     return cmd_dldldl(arg);
    if (strcmp(name, CMD_CAL) == 0)        return flight_fsm_state() <= FSM_ARMED && sensors_calibrate_ground();
    if (strcmp(name, CMD_SET_TIME) == 0)   return time_sync_set_from_string(arg);
    if (strcmp(name, CMD_RESET) == 0)      return cmd_reset_mission();
    if (strcmp(name, CMD_ARM) == 0)        return flight_fsm_arm();
    if (strcmp(name, CMD_SERVO) == 0)      return cmd_servo(arg);
    if (strcmp(name, CMD_BUZZER) == 0)     return cmd_buzzer(arg);
    if (strcmp(name, CMD_FINISH) == 0)     return cmd_finish();
    return false;                          // comando desconocido
}


/* ---------- Funciones públicas ---------- */

void commands_allow_finish(void)
{
    finish_allowed = true;
}

bool commands_finish_requested(void)
{
    return finish_requested;
}

bool commands_handle(const char *msg)
{
    // Copia para poder trocearla: "CMD,<TEAM_ID>,<COMANDO>,<ARG>"
    char buf[WIO_E5_MAX_MSG];
    strncpy(buf, msg, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    trim_end(buf);

    char *prefix = buf;
    char *team = strchr(prefix, ',');
    if (team == NULL) return false;
    *team++ = '\0';

    char *name = strchr(team, ',');
    if (name == NULL) return false;
    *name++ = '\0';

    char *arg = strchr(name, ',');     // el argumento es opcional y puede llevar espacios
    if (arg != NULL) *arg++ = '\0';
    else             arg = name + strlen(name);   // ""

    if (strcmp(prefix, CMD_PREFIX) != 0) return false;   // no es un comando
    if (strcmp(team, TEAM_NUMBER) != 0)  return false;   // es de otro equipo: ni caso, ni ACK

    bool ok = execute(name, arg);

    char ack[48];
    snprintf(ack, sizeof(ack), "%s:%s", name, ok ? CMD_ACK_OK : CMD_ACK_ERR);
    telemetry_set_ack(ack);
    return true;
}
