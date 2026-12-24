#include "stm32f4xx_hal.h"
#include <stdio.h>           // snprintf

#include "bench_test.h"
#include "board_config.h"
#include "sat_data.h"

#include "atgm336h.h"
#include "battery.h"
#include "bno055.h"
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


/* ¿Ha fallado algo durante la prueba?
 * Está fuera de las funciones para que la puedas ver en el Watch del depurador.
 * false = todo bien (LED parpadea) / true = algo falló (LED fijo). */
bool bench_error = false;

/* Calibración del BNO055, de 0 (nada) a 3 (calibrado). Para verla en el Watch. */
uint8_t imu_cal_sys, imu_cal_gyro, imu_cal_accel, imu_cal_mag;

/* GPS: ¿llegan frases? (cableado OK) y pulsos PPS recibidos. Para verlo en el Watch. */
bool     gps_alive = false;
uint32_t gps_pps = 0;

/* Último mensaje recibido por radio y su RSSI. Para verlo en el Watch. */
char    bench_last_rx[WIO_E5_MAX_MSG];
int16_t bench_last_rssi = 0;

/* Barrido automático de servos. Se para en cuanto llega un comando,
 * para no pisar lo que haya hecho (SERVO, SEPARAR, PARACAIDAS...). */
static bool servo_sweep = true;

/* true después del comando FIN: la prueba ha terminado. Para verlo en el Watch. */
bool bench_finished = false;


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

/* LED de estado: fijo si algo falló, parpadea si todo va bien. */
static void status_led(uint32_t now)
{
    static uint32_t last_led = 0;

    if (bench_error) {
        led_on();                          // algo falló → LED fijo
    } else if (now - last_led >= LED_PERIOD_MS) {
        last_led = now;
        led_toggle();                      // todo bien → parpadea
    }
}

/* n pitidos cortos (bloquea; solo se usa al terminar la prueba). */
static void beep(int n)
{
    for (int i = 0; i < n; i++) {
        buzzer_on();
        HAL_Delay(150);
        buzzer_off();
        HAL_Delay(150);
    }
}

/* Comando FIN: servos cerrados, último paquete, SD cerrada y aviso con el buzzer. */
static void finish_test(void)
{
    servo_sweep = false;
    servos_closed();
    flight_fsm_reset();                 // olvida SEPARAR / PARACAIDAS (solo en estado 0)

    // Último paquete: lleva el ACK=FIN:OK a tierra y queda escrito en la SD
    sat.status = flight_fsm_official_status();
    ias_update(&sat);
    if (!telemetry_send(&sat)) bench_error = true;
    if (!logger_close())       bench_error = true;

    bench_finished = true;
    beep(bench_error ? 5 : 2);          // 2 = sin errores, 5 = hubo algún error
}


void bench_test_init(void)
{
    commands_allow_finish();            // FIN solo existe en la prueba en banco

    // --- Servos: el ORDEN importa ---
    // 1. Arrancar el PWM (si falla, lo apuntamos como error)
    if (!servo_init()) {
        bench_error = true;
    }
    // 2. Estado de vuelo (en banco se queda en 0) y servos en su sitio ANTES de darles corriente
    flight_fsm_init();
    // 3. Ahora sí, dar corriente (así no dan un salto al encender)
    servo_power_on();

    // --- Sensores (BMP388, BNO055, GPS) y radio ---
    if (!sensors_init()) bench_error = true;   // ~1,5 s
    if (!wio_e5_init())  bench_error = true;   // ~1 s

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

    // --- Tarea 1: radio y comandos de tierra (en cada vuelta) ---
    wio_e5_update();                   // también tras FIN: termina de enviar el último paquete

    if (bench_finished) {              // prueba terminada: solo el LED (reiniciar para repetirla)
        status_led(now);
        return;
    }

    char msg[WIO_E5_MAX_MSG];
    if (wio_e5_receive(msg, sizeof(msg))) {
        snprintf(bench_last_rx, sizeof(bench_last_rx), "%s", msg);
        bench_last_rssi = wio_e5_last_rssi();
        if (commands_handle(msg)) {
            servo_sweep = false;           // ha llegado un comando: parar el barrido
        }
        if (commands_finish_requested()) {
            finish_test();
            return;
        }
    }

    // --- Tarea 2: batería ---
    static uint32_t last_bat = 0;      // cuándo medí la batería por última vez

    if (now - last_bat >= VBAT_PERIOD_MS) {
        last_bat = now;
        if (!battery_read(&sat.vbat)) {   // si la lectura falla...
            bench_error = true;           //   ...lo apuntamos
        }
    }

    // --- Tarea 3: sensores (BMP388 + BNO055 + GPS) ---
    static uint32_t last_sensor = 0;

    if (now - last_sensor >= SENSOR_PERIOD_MS) {
        last_sensor = now;
        if (!sensors_update(&sat)) {
            bench_error = true;
        }
        bno055_calibration(&imu_cal_sys, &imu_cal_gyro, &imu_cal_accel, &imu_cal_mag);
        gps_alive = atgm336h_alive();
        gps_pps   = atgm336h_pps_count();
    }

    // --- Tarea 4: servos (alternar cerrado <-> abierto), solo en estado 0 ---
    static uint32_t last_servo = 0;
    static bool servos_are_open = false;  // ¿en qué posición están ahora?

    if (servo_sweep && flight_fsm_state() == FSM_PREFLIGHT &&
        now - last_servo >= SERVO_TEST_PERIOD_MS) {
        last_servo = now;
        if (servos_are_open) {
            servos_closed();
        } else {
            servos_open();
        }
        servos_are_open = !servos_are_open;   // la próxima vez, al revés
    }

    // --- Tarea 5: telemetría por radio + SD a 1 Hz (req. 19) ---
    static uint32_t last_tlm = 0;

    if (now - last_tlm >= TELEMETRY_PERIOD_MS) {
        last_tlm = now;
        sat.status = flight_fsm_official_status();
        ias_update(&sat);
        if (!telemetry_send(&sat)) {      // suma 1 al paquete, lo guarda, SD + radio
            bench_error = true;
        }
    }

    // --- Tarea 6: LED de estado ---
    status_led(now);
}
