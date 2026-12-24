/* app.c */
#include "app.h"
#include "board_config.h"
#include "sat_data.h"
#include "bench_test.h"
#include "persist.h"

#include "battery.h"
#include "buzzer.h"
#include "led.h"
#include "servo.h"
#include "servo_power.h"
#include "wio_e5.h"

#include "commands.h"
#include "flight_fsm.h"
#include "ias.h"
#include "logger.h"
#include "sensors.h"
#include "telemetry.h"

#include "stm32f4xx_hal.h"   // HAL_GetTick, HAL_Delay

#ifndef BENCH_MODE
#define BENCH_MODE 1      // 1 = pruebas en banco, 0 = misión real
#endif

sat_data_t sat;

/* ¿Ha fallado algo? false = LED parpadea / true = LED fijo. Para verla en el Watch. */
bool mission_error = false;


/* ===================== MISIÓN REAL ===================== */
#if !BENCH_MODE   // solo se compila en modo vuelo

static void mission_init(void)
{
    // --- Servos: el ORDEN importa ---
    // 1. Arrancar el PWM
    if (!servo_init()) mission_error = true;
    // 2. Recuperar el estado de vuelo: coloca cada servo donde estaba antes de un reinicio
    flight_fsm_init();
    // 3. Dar corriente (en tierra ya no hace falta)
    if (flight_fsm_state() != FSM_LANDED) servo_power_on();

    // --- Sensores (BMP388, BNO055, GPS) y radio ---
    if (!sensors_init()) mission_error = true;
    if (!wio_e5_init())  mission_error = true;

    // --- Armado: el interruptor de encendido arma el satélite ---
    // Solo si no había un vuelo en curso (tras un reinicio se continúa donde estaba).
    // Antes se toma como 0 m el sitio donde se enciende.
    if (flight_fsm_state() == FSM_PREFLIGHT) {
        if (sensors_calibrate_ground()) flight_fsm_arm();
        else mission_error = true;     // sin barómetro no se arma (queda el comando ARM)
    }

    // --- SD: si había un vuelo en curso (packet_number > 0), seguir en el último LOG ---
    if (!logger_init(sat.packet_number > 0)) mission_error = true;

    // --- Pitido de arranque ---
    buzzer_on();
    HAL_Delay(200);
    buzzer_off();
}

static void mission_loop(void)
{
    uint32_t now = HAL_GetTick();

    // --- Radio: procesar respuestas y comandos de tierra (en cada vuelta) ---
    wio_e5_update();
    char msg[WIO_E5_MAX_MSG];
    if (wio_e5_receive(msg, sizeof(msg))) {
        commands_handle(msg);
    }

    // --- Sensores + máquina de estados (cada 50 ms) ---
    static uint32_t last_sensor = 0;
    if (now - last_sensor >= SENSOR_PERIOD_MS) {
        last_sensor = now;
        if (!sensors_update(&sat)) mission_error = true;
        flight_fsm_update(&sat);       // decide la fase y mueve los servos
    }

    // --- Batería (cada 500 ms) ---
    static uint32_t last_bat = 0;
    if (now - last_bat >= VBAT_PERIOD_MS) {
        last_bat = now;
        if (!battery_read(&sat.vbat)) mission_error = true;
    }

    // --- Telemetría: radio + SD a la vez (cada 1 s, req. 19) ---
    static uint32_t last_tlm = 0;
    if (now - last_tlm >= TELEMETRY_PERIOD_MS) {
        last_tlm = now;
        ias_update(&sat);              // código de error con los datos de ahora
        if (!telemetry_send(&sat)) mission_error = true;
    }

    // --- Baliza: en tierra, el buzzer pita para encontrar el satélite ---
    static uint32_t last_beacon = 0;
    if (flight_fsm_state() == FSM_LANDED && now - last_beacon >= BEACON_PERIOD_MS) {
        last_beacon = now;
        static bool beep = false;
        beep = !beep;
        if (beep) buzzer_on(); else buzzer_off();
    }

    // --- LED de estado ---
    static uint32_t last_led = 0;
    if (mission_error) {
        led_on();                      // algo falló → LED fijo
    } else if (now - last_led >= LED_PERIOD_MS) {
        last_led = now;
        led_toggle();                  // todo bien → parpadea
    }
}

#endif /* !BENCH_MODE */


/* ===================== ENTRADA DESDE main.c ===================== */

void app_init(void)
{
    // Requisito 17: recuperar lo guardado antes de un reinicio (0 / vacío si es un arranque en frío)
    persist_init();
    sat.packet_number = persist_get_packet_number();

#if BENCH_MODE
    bench_test_init();
#else
    mission_init();
#endif
}

void app_loop(void)
{
#if BENCH_MODE
    bench_test_loop();
#else
    mission_loop();
#endif
}
