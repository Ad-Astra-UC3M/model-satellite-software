/**
 * - Cada arranque normal crea un archivo NUEVO (prueba de banco = archivo propio).
 * - Si hay un vuelo en curso (p. ej. la MCU se reinició en pleno vuelo), se
 *   reabre el ÚLTIMO archivo y se sigue escribiendo al final: un vuelo = un archivo.
 * - Columnas en el orden del apartado 2.4, con fila de títulos y fila de unidades.
 * - La línea de datos la monta telemetry.c, así la SD y la radio llevan lo mismo.
 */
#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>

/**
 * Monta la SD y abre el archivo de log.
 * @param resume_flight  true  = había un vuelo en curso → reabrir el último LOG y añadir al final.
 *                       false = arranque normal → crear un LOG nuevo con cabecera.
 * @return true si la SD y el archivo están listos.
 */
bool logger_init(bool resume_flight);

/**
 * Escribe una línea (sin salto de línea; se añade aquí) y la guarda en la tarjeta (f_sync).
 * @return true si se ha escrito bien.
 */
bool logger_write_line(const char *line);

/** Guarda lo pendiente y cierra el archivo. Después ya no se escribe nada más. */
bool logger_close(void);

#endif /* LOGGER_H */
