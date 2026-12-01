/**
 * - Prueba en banco del hardware (se activa con BENCH_MODE = 1 en app.c).
 * - Batería cada 500 ms, servos abrir/cerrar cada 2 s, una línea en la SD cada 1 s.
 * - LED parpadeando = todo bien; fijo = algo ha fallado (bench_error = true).
 */
#ifndef BENCH_TEST_H
#define BENCH_TEST_H

void bench_test_init(void);   // una vez, desde app_init()
void bench_test_loop(void);   // una y otra vez, desde app_loop()

#endif /* BENCH_TEST_H */
