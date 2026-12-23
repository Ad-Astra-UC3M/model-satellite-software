/* Falso stm32f4xx_hal.h SOLO para probar en el PC.
 * flight_fsm.c hace #include "stm32f4xx_hal.h" para usar HAL_GetTick().
 * En el PC no existe la HAL de ST, así que ponemos aquí lo mínimo.
 * HAL_GetTick() la define sim_flight_fsm.c con un reloj inventado. */
#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H
#include <stdint.h>
uint32_t HAL_GetTick(void);
#endif
