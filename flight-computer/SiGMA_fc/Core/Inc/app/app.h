/**
 * - Punto de entrada de nuestro código: main.c solo llama a app_init() y app_loop().
 * - BENCH_MODE (en app.c) elige entre prueba en banco (1) y misión real (0).
 * - Misión real: sensores y máquina de estados cada 50 ms, batería cada 500 ms,
 *   telemetría (radio + SD) cada 1 s, comandos de tierra en cuanto llegan y baliza al aterrizar.
 * - Crea la ficha "sat" y recupera lo guardado antes de un reinicio (persist.h).
 */
#ifndef APP_H
#define APP_H

void app_init(void);   // una vez, al encender
void app_loop(void);   // una y otra vez, desde el while(1) de main.c

#endif /* APP_H */
