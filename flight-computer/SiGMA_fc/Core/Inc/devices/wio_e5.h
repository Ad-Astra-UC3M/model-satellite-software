/**
 * - Radio LoRa Wio-E5 por USART1 (PA9/PA10, 9600 baudios); reset en PA15 (RADIO_RST).
 * - Modo LoRa P2P (modo TEST del módulo), sin red: habla directamente con otra
 *   radio LoRa en tierra configurada igual (RADIO_... en board_config.h).
 * - Se controla con comandos AT. El envío no bloquea: wio_e5_send() lo encarga y
 *   wio_e5_update() sigue la respuesta y vuelve a dejar la radio escuchando.
 * - Lo que llega de tierra se recoge con wio_e5_receive() (ya convertido a texto).
 */
#ifndef WIO_E5_H
#define WIO_E5_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define WIO_E5_MAX_MSG  128   // tamaño máximo de un mensaje recibido de tierra

/**
 * Resetea el módulo, lo pone en LoRa P2P y lo deja escuchando. Tarda ~1 s.
 * @return true si el módulo ha respondido a todos los comandos.
 */
bool wio_e5_init(void);

/** Procesa las respuestas del módulo. Llamar en cada vuelta del bucle. */
void wio_e5_update(void);

/**
 * Envía un paquete de texto (sin comillas, máx. 240 caracteres). No bloquea.
 * @return true si se ha encargado el envío; false si la radio está ocupada o no está lista.
 */
bool wio_e5_send(const char *text);

/**
 * Recoge el último mensaje recibido de tierra.
 * @param out   Dónde se copia el texto.
 * @param size  Tamaño de out.
 * @return true si había un mensaje nuevo.
 */
bool wio_e5_receive(char *out, size_t size);

/** RSSI (dBm) del último mensaje recibido: cuanto más cerca de 0, mejor señal. */
int16_t wio_e5_last_rssi(void);

#endif /* WIO_E5_H */
