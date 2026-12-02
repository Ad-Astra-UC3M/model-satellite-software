#include "uart_rx.h"

#define MAX_CHANNELS 2   // GPS + radio

/* Canales arrancados, para poder reiniciarlos si la UART da error */
static uart_rx_t *channels[MAX_CHANNELS];


/** Posición donde va a escribir el DMA ahora mismo (el "head" del anillo). */
static uint16_t dma_head(const uart_rx_t *rx)
{
    // El contador del DMA cuenta hacia atrás lo que le queda para llegar al final
    return (uint16_t)(rx->size - __HAL_DMA_GET_COUNTER(rx->huart->hdmarx));
}

static bool restart(uart_rx_t *rx)
{
    rx->tail = 0;
    return HAL_UART_Receive_DMA(rx->huart, rx->buf, rx->size) == HAL_OK;
}


bool uart_rx_start(uart_rx_t *rx)
{
    // Apuntarlo en la lista (una sola vez)
    for (int i = 0; i < MAX_CHANNELS; i++) {
        if (channels[i] == rx) break;
        if (channels[i] == NULL) { channels[i] = rx; break; }
    }
    return restart(rx);
}

bool uart_rx_read(uart_rx_t *rx, uint8_t *byte)
{
    if (rx->tail == dma_head(rx)) return false;   // no ha llegado nada nuevo

    *byte = rx->buf[rx->tail];
    rx->tail = (uint16_t)((rx->tail + 1) % rx->size);
    return true;
}

void uart_rx_flush(uart_rx_t *rx)
{
    rx->tail = dma_head(rx);
}


/* La HAL llama a esta función cuando una UART da error (overrun, ruido...).
 * Con DMA, la HAL para la recepción: aquí la volvemos a arrancar. */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    for (int i = 0; i < MAX_CHANNELS; i++) {
        if (channels[i] != NULL && channels[i]->huart == huart) {
            restart(channels[i]);
        }
    }
}
