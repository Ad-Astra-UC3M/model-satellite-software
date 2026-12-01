/**
 * - Guarda datos en los registros de backup del RTC, que no se borran al reiniciar la MCU.
 * - Así el número de paquete y la hora de misión continúan tras un reinicio (req. 17 y 18).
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

/** Empezar una misión nueva: número de paquete a 0 (para un futuro comando de tierra). */
void persist_new_mission(void);

#endif /* PERSIST_H */
