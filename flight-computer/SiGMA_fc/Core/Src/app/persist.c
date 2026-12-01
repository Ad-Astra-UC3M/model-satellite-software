#include "persist.h"
#include "rtc.h"   // hrtc

#define PERSIST_MAGIC   0x5A7E2026UL   // cualquier valor raro; al encender en frío el registro vale 0

#define REG_MAGIC       RTC_BKP_DR0
#define REG_PACKET      RTC_BKP_DR1

bool persist_is_valid(void)
{
    return HAL_RTCEx_BKUPRead(&hrtc, REG_MAGIC) == PERSIST_MAGIC;
}

void persist_init(void)
{
    if (!persist_is_valid()) {
        // Arranque "en frío": no hay nada guardado → empezar de cero y marcar como válido
        HAL_RTCEx_BKUPWrite(&hrtc, REG_PACKET, 0);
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

void persist_new_mission(void)
{
    HAL_RTCEx_BKUPWrite(&hrtc, REG_PACKET, 0);
}
