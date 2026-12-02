#include "wio_e5.h"
#include "main.h"          // RADIO_RST_Pin
#include "board_config.h"  // RADIO_...
#include "uart_rx.h"
#include <stdio.h>         // snprintf
#include <stdlib.h>        // atoi
#include <string.h>

#define RADIO_RX_BUF_SIZE  512
#define LINE_MAX           300   // respuesta más larga: "+TEST: RX "<hex>"" de un mensaje de tierra
#define TX_MAX_PAYLOAD     240

static uint8_t rx_buf[RADIO_RX_BUF_SIZE];
static uart_rx_t rx = { &huart1, rx_buf, RADIO_RX_BUF_SIZE, 0 };

/* Estado de la radio */
typedef enum {
    RADIO_OFF,          // sin inicializar o falló el init
    RADIO_LISTENING,    // escuchando: lista para enviar o recibir
    RADIO_SENDING,      // enviando un paquete, esperando "TX DONE"
    RADIO_BACK_TO_RX    // envío terminado: hay que volver a ponerla a escuchar
} radio_state_t;

static radio_state_t state = RADIO_OFF;
static uint32_t tx_start = 0;

static char     line[LINE_MAX];      // línea de respuesta que se está recibiendo
static uint16_t line_len = 0;
static char     tx_buf[TX_MAX_PAYLOAD + 32];   // el envío por interrupción lee de aquí: no puede ser local

static char     rx_msg[WIO_E5_MAX_MSG];
static bool     rx_ready = false;
static int16_t  last_rssi = 0;


/* ---------- Lectura de respuestas línea a línea ---------- */

/** Junta bytes recibidos hasta completar una línea. @return true si hay una línea en "line". */
static bool poll_line(void)
{
    uint8_t b;
    while (uart_rx_read(&rx, &b)) {
        if (b == '\r') continue;
        if (b == '\n') {
            if (line_len == 0) continue;   // línea vacía
            line[line_len] = '\0';
            line_len = 0;
            return true;
        }
        if (line_len < LINE_MAX - 1) line[line_len++] = (char)b;
    }
    return false;
}

/** Envía un comando AT y espera una respuesta que contenga "expect" (bloquea; solo en el init). */
static bool at_cmd(const char *cmd, const char *expect, uint32_t timeout_ms)
{
    uart_rx_flush(&rx);
    line_len = 0;
    if (HAL_UART_Transmit(&huart1, (const uint8_t *)cmd, (uint16_t)strlen(cmd), 100) != HAL_OK) return false;

    uint32_t t0 = HAL_GetTick();
    while (HAL_GetTick() - t0 < timeout_ms) {
        if (poll_line() && strstr(line, expect) != NULL) return true;
    }
    return false;
}

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

/** Interpreta una línea que llega del módulo mientras funciona. */
static void handle_line(const char *l)
{
    // Fin de un envío
    if (strstr(l, "TX DONE") != NULL) {
        if (state == RADIO_SENDING) state = RADIO_BACK_TO_RX;
        return;
    }

    // "+TEST: LEN:12, RSSI:-50, SNR:9" → antes de cada mensaje recibido
    const char *p = strstr(l, "RSSI:");
    if (p != NULL) last_rssi = (int16_t)atoi(p + 5);

    // "+TEST: RX "48656C6C6F"" → el mensaje viene en hexadecimal
    p = strstr(l, "+TEST: RX \"");
    if (p != NULL) {
        p += strlen("+TEST: RX \"");
        size_t i = 0;
        while (p[0] != '"' && p[0] != '\0' && p[1] != '\0' && i < sizeof(rx_msg) - 1) {
            int hi = hex_value(p[0]), lo = hex_value(p[1]);
            if (hi < 0 || lo < 0) break;
            rx_msg[i++] = (char)(hi << 4 | lo);
            p += 2;
        }
        rx_msg[i] = '\0';
        rx_ready = (i > 0);
    }
}


/* ---------- Funciones públicas ---------- */

bool wio_e5_init(void)
{
    state = RADIO_OFF;
    if (!uart_rx_start(&rx)) return false;

    // 1. Reset por hardware (RST activo a nivel bajo)
    HAL_GPIO_WritePin(RADIO_RST_GPIO_Port, RADIO_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(RADIO_RST_GPIO_Port, RADIO_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(500);

    // 2. ¿Responde? (varios intentos: tras el reset puede tardar un poco)
    bool ok = false;
    for (int i = 0; i < 5 && !ok; i++) ok = at_cmd("AT\r\n", "+AT: OK", 300);
    if (!ok) return false;

    // 3. Modo LoRa P2P y parámetros de radio (tierra tiene que usar los mismos)
    if (!at_cmd("AT+MODE=TEST\r\n", "+MODE: TEST", 1000)) return false;

    char cfg[80];
    snprintf(cfg, sizeof(cfg), "AT+TEST=RFCFG,%u,SF%u,%u,12,15,%d,ON,OFF,OFF\r\n",
             RADIO_FREQ_MHZ, RADIO_SF, RADIO_BW_KHZ, RADIO_TX_POWER_DBM);
    if (!at_cmd(cfg, "+TEST: RFCFG", 1000)) return false;

    // 4. Quedarse escuchando
    if (!at_cmd("AT+TEST=RXLRPKT\r\n", "+TEST: RXLRPKT", 1000)) return false;

    state = RADIO_LISTENING;
    return true;
}

void wio_e5_update(void)
{
    if (state == RADIO_OFF) return;

    while (poll_line()) handle_line(line);

    // Si "TX DONE" no llega a tiempo, se da el envío por terminado igualmente
    if (state == RADIO_SENDING && HAL_GetTick() - tx_start > RADIO_TX_TIMEOUT_MS) {
        state = RADIO_BACK_TO_RX;
    }

    // Tras enviar, el módulo deja de escuchar: volver a ponerlo en recepción
    if (state == RADIO_BACK_TO_RX && huart1.gState == HAL_UART_STATE_READY) {
        static const char cmd[] = "AT+TEST=RXLRPKT\r\n";
        if (HAL_UART_Transmit_IT(&huart1, (const uint8_t *)cmd, sizeof(cmd) - 1) == HAL_OK) {
            state = RADIO_LISTENING;
        }
    }
}

bool wio_e5_send(const char *text)
{
    if (state != RADIO_LISTENING) return false;

    size_t n = strlen(text);
    if (n == 0 || n > TX_MAX_PAYLOAD || strchr(text, '"') != NULL) return false;

    int len = snprintf(tx_buf, sizeof(tx_buf), "AT+TEST=TXLRSTR,\"%s\"\r\n", text);
    if (HAL_UART_Transmit_IT(&huart1, (const uint8_t *)tx_buf, (uint16_t)len) != HAL_OK) return false;

    state = RADIO_SENDING;
    tx_start = HAL_GetTick();
    return true;
}

bool wio_e5_receive(char *out, size_t size)
{
    if (!rx_ready || size == 0) return false;
    strncpy(out, rx_msg, size - 1);
    out[size - 1] = '\0';
    rx_ready = false;
    return true;
}

int16_t wio_e5_last_rssi(void)
{
    return last_rssi;
}
