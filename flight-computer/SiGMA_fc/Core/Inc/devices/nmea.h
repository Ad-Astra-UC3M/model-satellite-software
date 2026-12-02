/**
 * - Intérprete de frases NMEA (el texto que envían los GPS: "$GNGGA,...*4F").
 * - Se le pasa carácter a carácter; cuando completa una frase válida (checksum OK)
 *   actualiza los datos.
 * - Entiende GGA (posición, altitud, satélites) y RMC (hora y fecha UTC).
 *   Acepta cualquier constelación (GP, GN, BD, GL...).
 */
#ifndef NMEA_H
#define NMEA_H

#include <stdbool.h>
#include <stdint.h>

#define NMEA_MAX_LINE 100   // una frase NMEA tiene como máximo 82 caracteres

/** Datos que se sacan de las frases. */
typedef struct {
    bool     fix;            // true = el GPS tiene posición válida
    double   lat, lon;       // grados; negativo = Sur / Oeste
    float    alt_m;          // altitud sobre el nivel del mar, m
    uint8_t  satellites;     // satélites usados
    bool     time_valid;     // hora UTC válida
    uint8_t  hour, min, sec;
    bool     date_valid;     // fecha UTC válida
    uint8_t  day, month, year;   // year = 2 cifras (26 = 2026)
} nmea_data_t;

/** Estado interno del intérprete (la frase que se está recibiendo). */
typedef struct {
    char    line[NMEA_MAX_LINE];
    uint8_t len;
} nmea_parser_t;

/**
 * Procesa un carácter recibido del GPS.
 * @param p    Estado del intérprete.
 * @param c    Carácter recibido.
 * @param out  Datos que se actualizan cuando se completa una frase GGA o RMC.
 * @return true si este carácter ha completado una frase válida y *out ha cambiado.
 */
bool nmea_feed(nmea_parser_t *p, char c, nmea_data_t *out);

#endif /* NMEA_H */
