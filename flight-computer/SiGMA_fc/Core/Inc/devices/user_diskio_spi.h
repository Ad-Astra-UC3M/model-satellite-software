/**
 * - Driver de la tarjeta SD por SPI2 (CS = PB12).
 * - Lee y escribe sectores de 512 bytes; los archivos los gestiona FatFs.
 * - No se llama directamente: lo usa FatFs a través de user_diskio.c. Para guardar datos, usa logger.h.
 * - Inicializa a ~390 kHz y luego sube a ~6 MHz.
 */
#ifndef USER_DISKIO_SPI_H
#define USER_DISKIO_SPI_H

#include "diskio.h"   // tipos de FatFs: DSTATUS, DRESULT, BYTE, DWORD, UINT

DSTATUS USER_SPI_initialize(BYTE pdrv);                                          // prepara la tarjeta
DSTATUS USER_SPI_status(BYTE pdrv);                                              // ¿está lista?
DRESULT USER_SPI_read(BYTE pdrv, BYTE *buff, DWORD sector, UINT count);          // leer sectores
DRESULT USER_SPI_write(BYTE pdrv, const BYTE *buff, DWORD sector, UINT count);   // escribir sectores
DRESULT USER_SPI_ioctl(BYTE pdrv, BYTE cmd, void *buff);                         // sync, tamaño de la tarjeta...

#endif /* USER_DISKIO_SPI_H */
