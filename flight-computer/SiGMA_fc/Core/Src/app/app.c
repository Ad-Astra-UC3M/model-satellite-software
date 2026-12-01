/* app.c */
#include "app.h"
#include "sat_data.h"
#include "bench_test.h"
#include "persist.h"

#define BENCH_MODE 1      // 1 = pruebas en banco, 0 = misión real

sat_data_t sat;

void app_init(void)
{
    // Requisito 17: recuperar el número de paquete guardado antes del reinicio
    // (0 si es un arranque en frío). Vale para banco y para vuelo.
    persist_init();
    sat.packet_number = persist_get_packet_number();

#if BENCH_MODE
    bench_test_init();
#else
    // inicialización de la misión real (más adelante)
#endif
}

void app_loop(void)
{
#if BENCH_MODE
    bench_test_loop();
#else
    // lógica de vuelo (más adelante)
#endif
}