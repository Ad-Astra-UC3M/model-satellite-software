#include "user_diskio_spi.h"
#include "main.h"   // SD_CS_Pin, SD_CS_GPIO_Port
#include "spi.h"    // hspi1

/* ---------- Velocidades del SPI1 (reloj APB2 = 100 MHz) ---------- */
#define SD_SPI_SLOW   SPI_BAUDRATEPRESCALER_256   // 100 MHz / 256 = 390 kHz (inicialización)
#define SD_SPI_FAST   SPI_BAUDRATEPRESCALER_16    // 100 MHz / 16 = 6.25 MHz (lectura/escritura)

/* ---------- Comandos SD (los ACMD llevan el bit 0x80) ---------- */
#define CMD0    (0)          // GO_IDLE_STATE
#define CMD1    (1)          // SEND_OP_COND (MMC)
#define ACMD41  (0x80 + 41)  // SEND_OP_COND (SDC)
#define CMD8    (8)          // SEND_IF_COND
#define CMD9    (9)          // SEND_CSD
#define CMD12   (12)         // STOP_TRANSMISSION
#define CMD16   (16)         // SET_BLOCKLEN
#define CMD17   (17)         // READ_SINGLE_BLOCK
#define CMD18   (18)         // READ_MULTIPLE_BLOCK
#define ACMD23  (0x80 + 23)  // SET_WR_BLK_ERASE_COUNT
#define CMD24   (24)         // WRITE_BLOCK
#define CMD25   (25)         // WRITE_MULTIPLE_BLOCK
#define CMD55   (55)         // APP_CMD
#define CMD58   (58)         // READ_OCR

/* ---------- Tipo de tarjeta ---------- */
#define CT_MMC    0x01
#define CT_SD1    0x02
#define CT_SD2    0x04
#define CT_SDC    (CT_SD1 | CT_SD2)
#define CT_BLOCK  0x08   // direccionamiento por sector (SDHC/SDXC)

static volatile DSTATUS Stat = STA_NOINIT;
static BYTE CardType = 0;

/* =================== Funciones internas de SPI =================== */

static void spi_set_speed(uint32_t prescaler)
{
    __HAL_SPI_DISABLE(&hspi1);
    MODIFY_REG(hspi1.Instance->CR1, SPI_CR1_BR, prescaler);
    hspi1.Init.BaudRatePrescaler = prescaler;
    __HAL_SPI_ENABLE(&hspi1);
}

static void cs_high(void) { HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET); }
static void cs_low(void)  { HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_RESET); }

/** Envía un byte y devuelve el que llega a la vez (SPI es full-duplex). */
static BYTE xchg(BYTE data)
{
    BYTE rx = 0xFF;
    HAL_SPI_TransmitReceive(&hspi1, &data, &rx, 1, 50);
    return rx;
}

static void rcvr_multi(BYTE *buff, UINT n)
{
    while (n--) *buff++ = xchg(0xFF);
}

static void xmit_multi(const BYTE *buff, UINT n)
{
    while (n--) xchg(*buff++);
}

/** Espera a que la tarjeta deje de estar ocupada (devuelve 0xFF). */
static int wait_ready(uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    do {
        if (xchg(0xFF) == 0xFF) return 1;
    } while (HAL_GetTick() - t0 < timeout_ms);
    return 0;
}

static void deselect(void)
{
    cs_high();
    xchg(0xFF);   // un ciclo extra para que la tarjeta suelte MISO
}

static int select(void)
{
    cs_low();
    xchg(0xFF);
    if (wait_ready(500)) return 1;
    deselect();
    return 0;
}

/** Recibe un bloque de datos (token 0xFE + datos + CRC). */
static int rcvr_datablock(BYTE *buff, UINT btr)
{
    BYTE token;
    uint32_t t0 = HAL_GetTick();
    do {
        token = xchg(0xFF);
    } while (token == 0xFF && HAL_GetTick() - t0 < 200);
    if (token != 0xFE) return 0;

    rcvr_multi(buff, btr);
    xchg(0xFF); xchg(0xFF);   // descartar CRC
    return 1;
}

/** Envía un bloque de 512 bytes con el token indicado (0xFE, 0xFC o 0xFD = stop). */
static int xmit_datablock(const BYTE *buff, BYTE token)
{
    if (!wait_ready(500)) return 0;

    xchg(token);
    if (token != 0xFD) {
        xmit_multi(buff, 512);
        xchg(0xFF); xchg(0xFF);           // CRC (no se comprueba)
        BYTE resp = xchg(0xFF);
        if ((resp & 0x1F) != 0x05) return 0;   // datos no aceptados
    }
    return 1;
}

/** Envía un comando a la tarjeta y devuelve la respuesta R1. */
static BYTE send_cmd(BYTE cmd, DWORD arg)
{
    BYTE n, res;

    if (cmd & 0x80) {             // ACMD = CMD55 + CMD
        cmd &= 0x7F;
        res = send_cmd(CMD55, 0);
        if (res > 1) return res;
    }

    if (cmd != CMD12) {
        deselect();
        if (!select()) return 0xFF;
    }

    xchg(0x40 | cmd);
    xchg((BYTE)(arg >> 24));
    xchg((BYTE)(arg >> 16));
    xchg((BYTE)(arg >> 8));
    xchg((BYTE)arg);
    n = 0x01;                      // CRC falso + bit de stop
    if (cmd == CMD0) n = 0x95;     // CRC válido para CMD0(0)
    if (cmd == CMD8) n = 0x87;     // CRC válido para CMD8(0x1AA)
    xchg(n);

    if (cmd == CMD12) xchg(0xFF);  // saltar un byte tras STOP

    n = 10;
    do {
        res = xchg(0xFF);
    } while ((res & 0x80) && --n);

    return res;
}

/* =================== Funciones públicas (para FatFs) =================== */

DSTATUS USER_SPI_initialize(BYTE pdrv)
{
    BYTE n, cmd, ty = 0, ocr[4];

    if (pdrv != 0) return STA_NOINIT;

    spi_set_speed(SD_SPI_SLOW);

    // 80 ciclos de reloj con CS alto para "despertar" la tarjeta
    cs_high();
    for (n = 10; n; n--) xchg(0xFF);

    if (send_cmd(CMD0, 0) == 1) {                      // entrar en modo SPI
        uint32_t t0 = HAL_GetTick();
        if (send_cmd(CMD8, 0x1AA) == 1) {              // SD v2
            for (n = 0; n < 4; n++) ocr[n] = xchg(0xFF);
            if (ocr[2] == 0x01 && ocr[3] == 0xAA) {    // acepta 2.7–3.6 V
                while (HAL_GetTick() - t0 < 1000 && send_cmd(ACMD41, 1UL << 30)) ;
                if (HAL_GetTick() - t0 < 1000 && send_cmd(CMD58, 0) == 0) {
                    for (n = 0; n < 4; n++) ocr[n] = xchg(0xFF);
                    ty = (ocr[0] & 0x40) ? (CT_SD2 | CT_BLOCK) : CT_SD2;
                }
            }
        } else {                                       // SD v1 o MMC
            if (send_cmd(ACMD41, 0) <= 1) { ty = CT_SD1; cmd = ACMD41; }
            else                          { ty = CT_MMC; cmd = CMD1;   }
            while (HAL_GetTick() - t0 < 1000 && send_cmd(cmd, 0)) ;
            if (HAL_GetTick() - t0 >= 1000 || send_cmd(CMD16, 512) != 0) ty = 0;
        }
    }

    CardType = ty;
    deselect();

    if (ty) {
        spi_set_speed(SD_SPI_FAST);
        Stat &= ~STA_NOINIT;
    } else {
        Stat = STA_NOINIT;
    }
    return Stat;
}

DSTATUS USER_SPI_status(BYTE pdrv)
{
    if (pdrv != 0) return STA_NOINIT;
    return Stat;
}

DRESULT USER_SPI_read(BYTE pdrv, BYTE *buff, DWORD sector, UINT count)
{
    if (pdrv != 0 || count == 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    if (!(CardType & CT_BLOCK)) sector *= 512;   // SDSC usa direcciones en bytes

    if (count == 1) {
        if (send_cmd(CMD17, sector) == 0 && rcvr_datablock(buff, 512)) count = 0;
    } else {
        if (send_cmd(CMD18, sector) == 0) {
            do {
                if (!rcvr_datablock(buff, 512)) break;
                buff += 512;
            } while (--count);
            send_cmd(CMD12, 0);
        }
    }
    deselect();
    return count ? RES_ERROR : RES_OK;
}

DRESULT USER_SPI_write(BYTE pdrv, const BYTE *buff, DWORD sector, UINT count)
{
    if (pdrv != 0 || count == 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    if (!(CardType & CT_BLOCK)) sector *= 512;

    if (count == 1) {
        if (send_cmd(CMD24, sector) == 0 && xmit_datablock(buff, 0xFE)) count = 0;
    } else {
        if (CardType & CT_SDC) send_cmd(ACMD23, count);
        if (send_cmd(CMD25, sector) == 0) {
            do {
                if (!xmit_datablock(buff, 0xFC)) break;
                buff += 512;
            } while (--count);
            if (!xmit_datablock(0, 0xFD)) count = 1;
        }
    }
    deselect();
    return count ? RES_ERROR : RES_OK;
}

DRESULT USER_SPI_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    DRESULT res = RES_ERROR;
    BYTE csd[16];

    if (pdrv != 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    switch (cmd) {
    case CTRL_SYNC:                 // esperar a que termine cualquier escritura
        if (select()) res = RES_OK;
        break;

    case GET_SECTOR_COUNT:          // número de sectores (lo usa f_mkfs)
        if (send_cmd(CMD9, 0) == 0 && rcvr_datablock(csd, 16)) {
            DWORD csize;
            if ((csd[0] >> 6) == 1) {           // CSD v2 (SDHC/SDXC)
                csize = csd[9] + ((DWORD)csd[8] << 8) + ((DWORD)(csd[7] & 63) << 16) + 1;
                *(DWORD *)buff = csize << 10;
            } else {                            // CSD v1 (SDSC/MMC)
                BYTE n = (csd[5] & 15) + ((csd[10] & 128) >> 7) + ((csd[9] & 3) << 1) + 2;
                csize = (csd[8] >> 6) + ((DWORD)csd[7] << 2) + ((DWORD)(csd[6] & 3) << 10) + 1;
                *(DWORD *)buff = csize << (n - 9);
            }
            res = RES_OK;
        }
        break;

    case GET_SECTOR_SIZE:
        *(WORD *)buff = 512;
        res = RES_OK;
        break;

    case GET_BLOCK_SIZE:            // tamaño de borrado en sectores (1 = desconocido)
        *(DWORD *)buff = 1;
        res = RES_OK;
        break;

    default:
        res = RES_PARERR;
    }

    deselect();
    return res;
}
