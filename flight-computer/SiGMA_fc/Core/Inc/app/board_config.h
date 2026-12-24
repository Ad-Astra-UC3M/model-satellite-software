/**
 * - Tabla de constantes de la placa: todos los números de configuración en un solo sitio.
 * - El resto del código usa el nombre, nunca el número escrito a mano.
 * - Si cambia algo (batería, ángulos, periodos), se cambia solo aquí.
 * - Lo marcado como AJUSTAR son valores típicos a confirmar con la normativa / pruebas.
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

/* ---------- I2C (BMP388 + BNO055) ---------- */
#define GROUND_PRESSURE_SAMPLES  10     // medidas que se promedian para fijar la presión del suelo (0 m)
#define DESCENT_RATE_ALPHA       0.2f   // filtro de la velocidad de descenso (0–1; más bajo = más suave, más lento)

/* ---------- GPS (USART1) ---------- */
#define GPS_TIMEOUT_MS        2000   // si no llega ninguna frase en este tiempo, el GPS se da por perdido

/* ---------- Radio Wio-E5 (USART2), LoRa P2P — la estación de tierra tiene que usar lo mismo ---------- */
#define RADIO_FREQ_MHZ        868
#define RADIO_SF              7      // spreading factor (7 = más rápido, 12 = más alcance)
#define RADIO_BW_KHZ          125    // ancho de banda
#define RADIO_TX_POWER_DBM    14     // potencia de emisión (máx. legal en 868 MHz: 14 dBm)
#define RADIO_TX_TIMEOUT_MS   3000   // si no llega "TX DONE" en este tiempo, se da el envío por terminado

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

/* ---------- Estados de vuelo (flight_fsm) — AJUSTAR ---------- */
#define ASCENT_DETECT_ALT_M    5.0f   // por encima de esto (armado) se considera que está subiendo → código 1
#define MIN_APOGEE_ALT_M      20.0f   // el apogeo solo cuenta si antes ha subido al menos esto
#define APOGEE_DROP_M           3.0f   // apogeo = ha bajado esto desde la altitud máxima → Liberación
#define RELEASE_CONFIRM_MS     500    // tiempo en Liberación antes de pasar a Descenso conjunto
#define SEPARATION_ALT_M      30.0f   // altitud de separación de la carga útil (SRV1)
#define SEPARATION_CONFIRM_MS  500    // tiempo en Separación antes de pasar a Paracaídas
#define ARMS_DELAY_MS          1000    // tiempo mínimo en Paracaídas antes de poder abrir los brazos (SRV3)
#define ARMS_STABLE_DPS        30.0f   // estable = gira menos que esto (°/s)... AJUSTAR
#define ARMS_STABLE_TIME_MS    1000    // ...durante este tiempo seguido → abrir los brazos
#define ARMS_TIMEOUT_MS        6000    // si no se estabiliza, abrirlos igualmente (0 = nunca)
#define EMERGENCY_DESCENT_RATE 14.0f   // m/s: tras separar, más rápido que esto...
#define EMERGENCY_TIME_MS      2000    // ...durante este tiempo → paracaídas de emergencia (SRV2)
#define EMERGENCY_AUTO_ENABLED  0   // 1 = paracaídas de emergencia automático; 0 = desactivado (prueba edificio; real: 1)
#define PARACHUTE_OPENS_IN_FSM  1   // 1 = la secuencia abre el servo 2 tras separar (prueba edificio; real: 0)
#define LANDED_ALT_M           3.0f   // aterrizado: por debajo de esta altitud...
#define LANDED_RATE             1.0f   // ...con velocidad menor que esta (m/s)...
#define LANDED_TIME_MS         5000    // ...durante este tiempo
#define PAYLOAD_RATE_MIN        1.0f   // velocidad de descenso correcta de la carga útil (código de error 1). PROTOTIPO; competición: 8
#define PAYLOAD_RATE_MAX        3.0f   // PROTOTIPO (solo paracaídas, ~2 m/s); competición: 10
#define BEACON_PERIOD_MS       1000    // baliza tras aterrizar: buzzer 1 s sí / 1 s no

/* ---------- Tiempos del ciclo ---------- */
#define SENSOR_PERIOD_MS      50 //lectura de sensores y máquina de estados
#define LED_PERIOD_MS         500 //parpadeo del led

/* ---------- Telemetría ---------- */
#define TELEMETRY_PERIOD_MS  1000   // enviar por radio cada 1 Hz (y escribir en la SD a la vez, req. 19)
#define TEAM_NUMBER          "0000" // PENDIENTE: poner vuestro número de equipo (también es el TEAM_ID de los comandos)

/* ---------- Comandos de tierra: CMD,<TEAM_ID>,<COMANDO>,<ARG> ---------- */
#define CMD_PREFIX     "CMD"
#define CMD_SEPARATE   "SEPARAR"        // obligatorio (req. 7): separación manual, también en tierra
#define CMD_PARACHUTE  "PARACAIDAS"     // obligatorio (req. 10): paracaídas de emergencia
#define CMD_CAL        "CAL"            // presión del suelo = altitud 0 (estados 0 y 1)
#define CMD_SET_TIME   "SET_TIME"       // ARG = "dd/mm/aaaa hh:mm:ss"
#define CMD_RESET      "RESET_MISION"   // paquete y estado a 0 (en estado 0 o aterrizado)
#define CMD_ARM        "ARM"            // armar a mano (normalmente se arma solo al encender)
#define CMD_SERVO      "SERVO"          // ARG = "<1|2|3> <ángulo>" (solo en estado 0)
#define CMD_BUZZER     "BUZZER"         // ARG = "ON" / "OFF" (solo en estado 0)
#define CMD_FINISH     "FIN"            // solo en la prueba en banco: termina la prueba
#define CMD_ACK_OK     "OK"
#define CMD_ACK_ERR    "ERR"

#endif /* BOARD_CONFIG_H */
