#include "nmea.h"
#include <string.h>   // strchr, strncmp
#include <stdlib.h>   // strtod, strtol, atoi


/* ---------- Ayudas para trocear la frase por comas ---------- */

/** Devuelve el inicio del campo n (0 = "$GNGGA", 1 = el primero tras la coma...). */
static const char *field(const char *s, int n)
{
    while (n > 0 && *s) {
        if (*s == ',') n--;
        s++;
    }
    return s;
}

/** ¿El campo está vacío? (",," o justo antes del '*') */
static bool is_empty(const char *f)
{
    return *f == ',' || *f == '*' || *f == '\0';
}

/** Comprueba el checksum: XOR de todo lo que hay entre '$' y '*'. */
static bool checksum_ok(const char *s)
{
    const char *star = strchr(s, '*');
    if (s[0] != '$' || star == NULL || star[1] == '\0' || star[2] == '\0') return false;

    uint8_t sum = 0;
    for (const char *q = s + 1; q < star; q++) sum ^= (uint8_t)*q;
    return sum == (uint8_t)strtol(star + 1, NULL, 16);
}

/** "ddmm.mmmm" + 'N'/'S' (o "dddmm.mmmm" + 'E'/'W') → grados decimales. */
static double parse_coord(const char *f, const char *hemi)
{
    double v   = strtod(f, NULL);
    int    deg = (int)(v / 100.0);
    double res = deg + (v - deg * 100.0) / 60.0;
    if (*hemi == 'S' || *hemi == 'W') res = -res;
    return res;
}

/** "hhmmss.ss" → hora, minutos, segundos. */
static bool parse_time(const char *f, nmea_data_t *d)
{
    if (is_empty(f)) return false;
    d->hour = (uint8_t)((f[0] - '0') * 10 + (f[1] - '0'));
    d->min  = (uint8_t)((f[2] - '0') * 10 + (f[3] - '0'));
    d->sec  = (uint8_t)((f[4] - '0') * 10 + (f[5] - '0'));
    return true;
}


/* ---------- Frases ---------- */

/* $xxGGA,hhmmss,lat,N,lon,E,calidad,satélites,hdop,altitud,M,... */
static void parse_gga(const char *s, nmea_data_t *d)
{
    d->time_valid = parse_time(field(s, 1), d) || d->time_valid;

    int quality   = atoi(field(s, 6));   // 0 = sin posición
    d->fix        = quality > 0;
    d->satellites = (uint8_t)atoi(field(s, 7));

    if (d->fix) {
        d->lat   = parse_coord(field(s, 2), field(s, 3));
        d->lon   = parse_coord(field(s, 4), field(s, 5));
        d->alt_m = (float)strtod(field(s, 9), NULL);
    }
}

/* $xxRMC,hhmmss,A/V,lat,N,lon,E,velocidad,rumbo,ddmmyy,... */
static void parse_rmc(const char *s, nmea_data_t *d)
{
    d->time_valid = parse_time(field(s, 1), d) || d->time_valid;

    const char *date = field(s, 9);
    if (!is_empty(date)) {
        d->day   = (uint8_t)((date[0] - '0') * 10 + (date[1] - '0'));
        d->month = (uint8_t)((date[2] - '0') * 10 + (date[3] - '0'));
        d->year  = (uint8_t)((date[4] - '0') * 10 + (date[5] - '0'));
        d->date_valid = true;
    }
}

static bool parse_sentence(const char *s, nmea_data_t *d)
{
    if (!checksum_ok(s)) return false;

    // s = "$GNGGA,..." → el tipo empieza en s[3], sea cual sea la constelación
    if (strncmp(s + 3, "GGA,", 4) == 0) { parse_gga(s, d); return true; }
    if (strncmp(s + 3, "RMC,", 4) == 0) { parse_rmc(s, d); return true; }
    return false;   // otras frases (GSV, VTG...) no se usan
}


bool nmea_feed(nmea_parser_t *p, char c, nmea_data_t *out)
{
    if (c == '$') p->len = 0;           // empieza una frase nueva

    if (c == '\r' || c == '\n') {       // fin de frase
        if (p->len == 0) return false;
        p->line[p->len] = '\0';
        p->len = 0;
        return parse_sentence(p->line, out);
    }

    if (p->len < NMEA_MAX_LINE - 1) {
        p->line[p->len++] = c;
    } else {
        p->len = 0;                     // demasiado larga: basura, se descarta
    }
    return false;
}
