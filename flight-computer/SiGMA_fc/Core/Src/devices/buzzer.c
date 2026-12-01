#include "main.h"
#include "buzzer.h"

void buzzer_on(void)
{
    HAL_GPIO_WritePin(BZ_CTRL_GPIO_Port, BZ_CTRL_Pin, GPIO_PIN_SET);
}

void buzzer_off(void)
{
    HAL_GPIO_WritePin(BZ_CTRL_GPIO_Port, BZ_CTRL_Pin, GPIO_PIN_RESET);
}