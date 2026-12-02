#include "atgm336h.h"
#include "main.h"          // GPS_PPS_Pin
#include "board_config.h"  // GPS_TIMEOUT_MS
#include "uart_rx.h"

#define GPS_RX_BUF_SIZE 512   // ~0,5 s de datos a 9600 baudios

static uint8_t rx_buf[GPS_RX_BUF_SIZE];
static uart_rx_t rx = { &huart2, rx_buf, GPS_RX_BUF_SIZE, 0 };

static nmea_parser_t parser;
static nmea_data_t   data;
static uint32_t      last_sentence_tick = 0;   // cuándo llegó la última frase válida
static volatile uint32_t pps_count = 0;        // volatile: lo cambia una interrupción


bool atgm336h_init(void)
{
    return uart_rx_start(&rx);
}

void atgm336h_update(void)
{
    uint8_t b;
    while (uart_rx_read(&rx, &b)) {
        if (nmea_feed(&parser, (char)b, &data)) {
            last_sentence_tick = HAL_GetTick();
        }
    }
}

bool atgm336h_alive(void)
{
    return last_sentence_tick != 0 && HAL_GetTick() - last_sentence_tick < GPS_TIMEOUT_MS;
}

bool atgm336h_get(nmea_data_t *out)
{
    *out = data;
    return atgm336h_alive() && data.fix;
}

uint32_t atgm336h_pps_count(void)
{
    return pps_count;
}


/* La HAL llama a esta función en cada interrupción de pin (EXTI).
 * El único pin con interrupción del proyecto es el PPS del GPS (PB3). */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPS_PPS_Pin) {
        pps_count++;
    }
}
