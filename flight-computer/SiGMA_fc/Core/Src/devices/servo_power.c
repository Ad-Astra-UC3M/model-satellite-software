#include "servo_power.h"
#include "main.h"
#include <stdbool.h>

/* Líneas PWM de los servos (todas en el puerto B): SRV1, SRV2 y SRV3 */
#define PWM_PINS  (PWM_SRV1_Pin | PWM_SRV2_Pin | PWM_SRV3_Pin)

/** true = las líneas llevan el PWM del TIM3; false = fijas a 0 V.
 *  Sin corriente en los servos no debe salir señal: volvería a través de ellos. */
static void connect_pwm(bool connect)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = PWM_PINS;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    if (connect) {
        gpio.Mode      = GPIO_MODE_AF_PP;
        gpio.Alternate = GPIO_AF2_TIM3;
    } else {
        HAL_GPIO_WritePin(GPIOB, PWM_PINS, GPIO_PIN_RESET);
        gpio.Mode = GPIO_MODE_OUTPUT_PP;
    }
    HAL_GPIO_Init(GPIOB, &gpio);
}

void servo_power_on(void)
{
    HAL_GPIO_WritePin(CORTE_SERVOS_GPIO_Port, CORTE_SERVOS_Pin, GPIO_PIN_SET);
    connect_pwm(true);     // primero la corriente, después la señal
}

void servo_power_off(void)
{
    connect_pwm(false);    // primero quitar la señal, después la corriente
    HAL_GPIO_WritePin(CORTE_SERVOS_GPIO_Port, CORTE_SERVOS_Pin, GPIO_PIN_RESET);
}
