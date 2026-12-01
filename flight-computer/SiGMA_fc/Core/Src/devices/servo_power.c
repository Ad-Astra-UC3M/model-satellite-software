#include "servo_power.h"
#include "main.h"

void servo_power_on(void)
{
    HAL_GPIO_WritePin(CORTE_SERVOS_GPIO_Port, CORTE_SERVOS_Pin, GPIO_PIN_SET);
}

void servo_power_off(void)
{
    HAL_GPIO_WritePin(CORTE_SERVOS_GPIO_Port, CORTE_SERVOS_Pin, GPIO_PIN_RESET);
}