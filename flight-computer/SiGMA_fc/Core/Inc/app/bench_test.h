/**
 * - Prueba en banco del hardware (se activa con BENCH_MODE = 1 en app.c).
 * - Sensores (BMP388, BNO055, GPS) cada 50 ms, batería cada 500 ms, servos abrir/cerrar
 *   cada 2 s, telemetría por radio + SD cada 1 s.
 * - Acepta los comandos de tierra; al llegar el primero se para el barrido de servos.
 * - El comando FIN termina la prueba: cierra los servos, manda el último paquete, cierra
 *   la SD y pita 2 veces (sin errores) o 5 (con errores). Reiniciar para repetirla.
 * - LED parpadeando = todo bien; fijo = algo ha fallado (bench_error = true).
 * - En el Watch: bench_error, imu_cal_*, gps_alive, gps_pps, bench_last_rx, bench_last_rssi, sat.
 */
#ifndef BENCH_TEST_H
#define BENCH_TEST_H

void bench_test_init(void);   // una vez, desde app_init()
void bench_test_loop(void);   // una y otra vez, desde app_loop()

#endif /* BENCH_TEST_H */
