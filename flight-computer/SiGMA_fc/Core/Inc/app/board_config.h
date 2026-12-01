/**
 * - Tabla de constantes de la placa: todos los números de configuración en un solo sitio.
 * - El resto del código usa el nombre, nunca el número escrito a mano.
 * - Si cambia algo (batería, ángulos, periodos), se cambia solo aquí.
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/* ---------- Batería ---------- */
#define VBAT_DIVIDER_RATIO    3.2f   // (R8 + R9) / R9 = (22k + 10k) / 10k
#define VBAT_LOW_THRESHOLD_V  7.0f   // aviso (3,5 V/celda)
#define VBAT_EMPTY_V          6.6f   // 0 %   (3,3 V/celda)
#define VBAT_FULL_V           8.4f   // 100 % (4,2 V/celda)
#define VBAT_NUM_SAMPLES      8      // muestras para promediar
#define ADC_VREF              3.3f
#define ADC_MAX_COUNTS        4095.0f
#define VBAT_PERIOD_MS        500   // cada 500 ms mido la batería y la subo a sat.vbat

/* ---------- I2C ---------- */


/* ---------- Servos ---------- */
#define SEP_LOCKED_DEG     0.0f //separación cápsula
#define SEP_RELEASED_DEG  90.0f
#define PARA_CLOSED_DEG    0.0f //apertura paracaídas
#define PARA_OPEN_DEG     90.0f
#define ARMS_CLOSED_DEG    0.0f //apertura brazos
#define ARMS_OPEN_DEG     90.0f

#define SERVO_PULSE_MIN_US   500    // 0°
#define SERVO_PULSE_MAX_US  2500    // 180°
#define SERVO_TEST_PERIOD_MS 2000   // prueba en banco: cada 2 s los servos cambian cerrado <-> abierto

/* ---------- Tiempos del ciclo ---------- */
#define SENSOR_PERIOD_MS      50 //lectura del sensor y subida a SD
#define LED_PERIOD_MS         500 //parpadeo del led

/* ---------- Telemetría ---------- */
#define TELEMETRY_PERIOD_MS  1000   // enviar por radio cada 1 Hz (y escribir en la SD a la vez, req. 19)
#define TEAM_NUMBER          "0000" // PENDIENTE: poner vuestro número de equipo
#define LOG_DLDLDL           ""     // PENDIENTE: columna DLDLDL* del apartado 2.4 (vacía de momento)

#endif /* BOARD_CONFIG_H */
