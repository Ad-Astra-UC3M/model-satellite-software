/**
 * - Recepción por UART con DMA circular, compartida por el GPS (USART1) y la radio (USART2).
 * - El DMA va copiando solo cada byte que llega a un buffer en anillo; aquí se leen
 *   los bytes nuevos sin bloquear y sin interrupciones por cada carácter.
 * - Si la UART da un error (p. ej. overrun), la recepción se reinicia sola.
 */
#ifndef UART_RX_H
#define UART_RX_H

#include <stdbool.h>
#include <stdint.h>
#include "usart.h"   // UART_HandleTypeDef, huart1, huart2

/** Un canal de recepción: qué UART y en qué buffer deja los bytes el DMA. */
typedef struct {
    UART_HandleTypeDef *huart;   // &huart1 (GPS) o &huart2 (radio)
    uint8_t  *buf;               // buffer en anillo (lo escribe el DMA)
    uint16_t  size;              // tamaño del buffer
    uint16_t  tail;              // siguiente posición que nos toca leer
} uart_rx_t;

/**
 * Arranca la recepción por DMA de un canal.
 * @return true si el DMA ha arrancado.
 */
bool uart_rx_start(uart_rx_t *rx);

/**
 * Lee un byte recibido, si lo hay.
 * @return true si había un byte nuevo (queda en *byte); false si no hay nada.
 */
bool uart_rx_read(uart_rx_t *rx, uint8_t *byte);

/** Descarta todo lo recibido hasta ahora. */
void uart_rx_flush(uart_rx_t *rx);

#endif /* UART_RX_H */
