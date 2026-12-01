#include "stm32f4xx_hal.h"

#include "bench_test.h"
#include "board_config.h"
#include "sat_data.h"


#include "battery.h"
#include "buzzer.h"
#include "led.h"
#include "logger.h"
#include "persist.h"
#include "servo.h"
#include "servo_power.h"


/* ¿Ha fallado algo durante la prueba?
 * Está fuera de las funciones para que la puedas ver en el Watch del depurador.
 * false = todo bien (LED parpadea) / true = algo falló (LED fijo). */
bool bench_error = false;


/* Pone los 3 servos en la posición de "cerrado/bloqueado". */
static void servos_closed(void)
{
    servo_set_angle(SERVO_SEPARATION, SEP_LOCKED_DEG);
    servo_set_angle(SERVO_PARACHUTE,  PARA_CLOSED_DEG);
    servo_set_angle(SERVO_ARMS,       ARMS_CLOSED_DEG);
}

/* Pone los 3 servos en la posición de "abierto/soltado". */
static void servos_open(void)
{
    servo_set_angle(SERVO_SEPARATION, SEP_RELEASED_DEG);
    servo_set_angle(SERVO_PARACHUTE,  PARA_OPEN_DEG);
    servo_set_angle(SERVO_ARMS,       ARMS_OPEN_DEG);
}


void bench_test_init(void)
{
    // --- Servos: el ORDEN importa ---
    // 1. Arrancar el PWM (si falla, lo apuntamos como error)
    if (!servo_init()) {
        bench_error = true;
    }
    // 2. Decir a los servos dónde ponerse ANTES de darles corriente
    servos_closed();
    // 3. Ahora sí, dar corriente (así no dan un salto al encender)
    servo_power_on();

    // --- SD: abrir el archivo de log ---
    // Si packet_number > 0 es que había un vuelo/prueba en curso antes de un
    // reinicio (app_init lo ha recuperado de persist) → seguir en el último LOG.
    bool resume_flight = (sat.packet_number > 0);
    if (!logger_init(resume_flight)) {
        bench_error = true;               // sin SD o SD mal formateada → LED fijo
    }

    // --- Pitido de arranque: "¡he encendido!" ---
    buzzer_on();
    HAL_Delay(200);
    buzzer_off();
}

void bench_test_loop(void)
{
    uint32_t now = HAL_GetTick();      // ¿qué hora es? (ms desde el encendido)

    // --- Tarea 1: batería ---
    static uint32_t last_bat = 0;      // cuándo medí la batería por última vez

    if (now - last_bat >= VBAT_PERIOD_MS) {
        last_bat = now;
        if (!battery_read(&sat.vbat)) {   // si la lectura falla...
            bench_error = true;           //   ...lo apuntamos
        }
    }

    // --- Tarea 2: servos (alternar cerrado <-> abierto) ---
    static uint32_t last_servo = 0;
    static bool servos_are_open = false;  // ¿en qué posición están ahora?

    if (now - last_servo >= SERVO_TEST_PERIOD_MS) {
        last_servo = now;
        if (servos_are_open) {
            servos_closed();
        } else {
            servos_open();
        }
        servos_are_open = !servos_are_open;   // la próxima vez, al revés
    }

    // --- Tarea 3: guardar una línea en la SD a 1 Hz (req. 19) ---
    static uint32_t last_log = 0;

    if (now - last_log >= TELEMETRY_PERIOD_MS) {
        last_log = now;
        sat.packet_number++;              // en vuelo lo hará telemetry; en banco, aquí
        persist_set_packet_number(sat.packet_number);   // guardarlo por si hay un reinicio
        if (!logger_write(&sat)) {
            bench_error = true;
        }
    }

    // --- Tarea 4: LED de estado ---
    static uint32_t last_led = 0;

    if (bench_error) {
        led_on();                          // algo falló → LED fijo
    } else if (now - last_led >= LED_PERIOD_MS) {
        last_led = now;
        led_toggle();                      // todo bien → parpadea
    }
}
