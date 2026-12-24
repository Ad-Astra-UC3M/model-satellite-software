#include "persist.h"
#include "rtc.h"    // hrtc
#include <string.h> // memcpy

#define PERSIST_MAGIC   0x5A7E2026UL   // cualquier valor raro; al encender en frío el registro vale 0

#define REG_MAGIC       RTC_BKP_DR0
#define REG_PACKET      RTC_BKP_DR1
#define REG_GROUND_PA   RTC_BKP_DR2    // presión del suelo (float guardado como 32 bits)
#define REG_FSM         RTC_BKP_DR3    // estado (byte bajo) + banderas (segundo byte)

bool persist_is_valid(void)
{
    return HAL_RTCEx_BKUPRead(&hrtc, REG_MAGIC) == PERSIST_MAGIC;
}

void persist_init(void)
{
    if (!persist_is_valid()) {
        // Arranque "en frío": no hay nada guardado → empezar de cero y marcar como válido
        persist_new_mission();
        HAL_RTCEx_BKUPWrite(&hrtc, REG_GROUND_PA, 0);
        HAL_RTCEx_BKUPWrite(&hrtc, REG_MAGIC, PERSIST_MAGIC);
    }
}

uint32_t persist_get_packet_number(void)
{
    return HAL_RTCEx_BKUPRead(&hrtc, REG_PACKET);
}

void persist_set_packet_number(uint32_t packet_number)
{
    HAL_RTCEx_BKUPWrite(&hrtc, REG_PACKET, packet_number);
}

float persist_get_ground_pressure(void)
{
    // El registro guarda los 32 bits del float tal cual; memcpy los vuelve a convertir
    uint32_t raw = HAL_RTCEx_BKUPRead(&hrtc, REG_GROUND_PA);
    float pa;
    memcpy(&pa, &raw, sizeof(pa));
    return pa;
}

void persist_set_ground_pressure(float ground_pa)
{
    uint32_t raw;
    memcpy(&raw, &ground_pa, sizeof(raw));
    HAL_RTCEx_BKUPWrite(&hrtc, REG_GROUND_PA, raw);
}

void persist_get_fsm(uint8_t *state, uint8_t *flags)
{
    uint32_t v = HAL_RTCEx_BKUPRead(&hrtc, REG_FSM);
    *state = (uint8_t)(v & 0xFF);
    *flags = (uint8_t)((v >> 8) & 0xFF);
}

void persist_set_fsm(uint8_t state, uint8_t flags)
{
    HAL_RTCEx_BKUPWrite(&hrtc, REG_FSM, (uint32_t)state | ((uint32_t)flags << 8));
}

void persist_new_mission(void)
{
    HAL_RTCEx_BKUPWrite(&hrtc, REG_PACKET, 0);
    HAL_RTCEx_BKUPWrite(&hrtc, REG_FSM, 0);
}
