/**
 * - LED de estado en PC13 (LED_STATUS).
 * - Parpadeando = todo bien; fijo = ha fallado algo.
 * - Aquí solo se cambia el LED; cuándo hacerlo lo decide quien lo llama (HAL_GetTick).
 */
#ifndef LED_H
#define LED_H

void led_on(void);  /*para dejarlo encendido constante si hay error*/
void led_off(void); /*para dejarlo apagado constante, por ej cuando acabe la misión*/
void led_toggle(void);   // si está encendido lo apaga, y al revés

#endif /* LED_H */
