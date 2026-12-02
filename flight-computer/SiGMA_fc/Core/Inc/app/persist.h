/**
 * - Guarda datos en los registros de backup del RTC, que no se borran al reiniciar la MCU.
 * - Así el número de paquete, la hora de misión, la referencia de altitud, el estado de
 *   vuelo y el DLDLDL continúan tras un reinicio (req. 17 y 18).
 * - Se borran si se quita toda la alimentación y no hay pila en VBAT.
 */
#ifndef PERSIST_H
#define PERSIST_H

#include <stdbool.h>
#include <stdint.h>

/** true si los registros de backup tienen datos válidos (el RTC ya estaba en hora). */
bool persist_is_valid(void);

/** Llamar una vez al arrancar, después de los MX_..._Init(). Si no había datos válidos, los pone a cero. */
void persist_init(void);

/** Último número de paquete guardado (0 = no había vuelo/prueba en curso). */
uint32_t persist_get_packet_number(void);

/** Guarda el número de paquete actual (llamar cada vez que se incremente). */
void persist_set_packet_number(uint32_t packet_number);

/** Presión del suelo guardada, en Pa (0 = todavía no se ha medido). */
float persist_get_ground_pressure(void);

/** Guarda la presión del suelo (referencia de altitud 0 m), para que la altitud siga bien tras un reinicio. */
void persist_set_ground_pressure(float ground_pa);

/** Estado interno de flight_fsm (0–7) y sus banderas (separado, paracaídas, brazos). */
void persist_get_fsm(uint8_t *state, uint8_t *flags);
void persist_set_fsm(uint8_t state, uint8_t flags);

/** Código DLDLDL recibido de tierra (6 caracteres + '\0'; "" si no hay). */
void persist_get_dldldl(char out[7]);
void persist_set_dldldl(const char *code);

/** Misión nueva: número de paquete, estado de vuelo y DLDLDL a 0 (la presión del suelo se mantiene: eso lo hace CAL). */
void persist_new_mission(void);

#endif /* PERSIST_H */
