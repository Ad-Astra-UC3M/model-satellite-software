/**
 * - Buzzer ACTIVO en PB9 (BZ_CTRL): pin a 1 = suena, pin a 0 = calla.
 * - Empieza apagado (CubeMX deja el pin a 0).
 * - Uso: pitido de arranque y, en vuelo, baliza para encontrar el satélite.
 */
#ifndef BUZZER_H
#define BUZZER_H

void buzzer_on(void);   // empieza a sonar
void buzzer_off(void);  // deja de sonar

#endif /* BUZZER_H */
