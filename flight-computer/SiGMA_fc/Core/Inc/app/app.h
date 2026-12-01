/**
 * - Punto de entrada de nuestro código: main.c solo llama a app_init() y app_loop().
 * - BENCH_MODE (en app.c) elige entre prueba en banco (1) y misión real (0).
 * - Crea la ficha "sat" y recupera el número de paquete guardado (persist.h).
 */
#ifndef APP_H
#define APP_H

void app_init(void);   // una vez, al encender
void app_loop(void);   // una y otra vez, desde el while(1) de main.c

#endif /* APP_H */
