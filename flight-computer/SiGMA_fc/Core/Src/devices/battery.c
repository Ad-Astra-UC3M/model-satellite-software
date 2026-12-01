#include "battery.h"
#include "adc.h"            // hadc1 (CubeMX)
#include "board_config.h"   // constantes de la batería

/* ---------- Función interna (static = solo visible en este archivo) ---------- */

/** Hace UNA conversión del ADC y devuelve el valor bruto (0–4095). */
static bool read_raw(uint32_t *raw)
{
    if (HAL_ADC_Start(&hadc1) != HAL_OK) return false;
    /*Enciende el ADC y dile que mida. Si falla, se rinde y devuelve false*/

    if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK) {
        HAL_ADC_Stop(&hadc1);
        return false;
    }
    /*Espera a que termine, como mucho 10 milisegundos. Si tarda más, 
    apaga el ADC (para dejarlo limpio) y devuelve false*/

    *raw = HAL_ADC_GetValue(&hadc1);
    /*Recoge el número (0–4095) y lo mete en la caja 
    (*raw significa "lo que hay dentro de la caja")*/

    HAL_ADC_Stop(&hadc1);
    return true;
}

/* ---------- Funciones públicas (las del .h) ---------- */
bool battery_read(float *voltage)
{
    uint32_t sum = 0;

    // 1. Tomar varias muestras y sumarlas
    for (int i = 0; i < VBAT_NUM_SAMPLES; i++) {
        uint32_t raw;
        if (!read_raw(&raw)) return false;   // si una falla, lectura no válida
        sum += raw;
    }

    // 2. Media de las muestras
    float raw_avg = (float)sum / VBAT_NUM_SAMPLES;

    // 3. Valor bruto → tensión en el pin PA1
    float v_pin = raw_avg * (ADC_VREF / ADC_MAX_COUNTS);

    // 4. Deshacer el divisor → tensión real de la batería
    *voltage = v_pin * VBAT_DIVIDER_RATIO;

    return true;
}

bool battery_is_low(float voltage) /*true = batería baja*/
{
    return voltage < VBAT_LOW_THRESHOLD_V;
}

uint8_t battery_percent(float voltage) /*porcentaje de carga de la batería*/
{
    if (voltage <= VBAT_EMPTY_V) return 0;
    if (voltage >= VBAT_FULL_V)  return 100;

    float pct = (voltage - VBAT_EMPTY_V) / (VBAT_FULL_V - VBAT_EMPTY_V) * 100.0f;
    return (uint8_t)pct;
}