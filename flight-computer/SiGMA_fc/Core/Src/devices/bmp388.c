#include "bmp388.h"
#include "i2c.h"     // hi2c1
#include <math.h>    // powf

/* ---------- Direcciones I2C posibles (pin SDO a GND = 0x76, a VCC = 0x77) ---------- */
#define BMP388_ADDR_LOW    (0x76 << 1)   // la HAL usa la dirección desplazada 1 bit
#define BMP388_ADDR_HIGH   (0x77 << 1)

/* ---------- Registros ---------- */
#define REG_CHIP_ID    0x00   // vale 0x50 (BMP388) o 0x60 (BMP390)
#define REG_ERR        0x02
#define REG_DATA       0x04   // 6 bytes: presión (3) + temperatura (3)
#define REG_PWR_CTRL   0x1B
#define REG_OSR        0x1C
#define REG_ODR        0x1D
#define REG_CONFIG     0x1F
#define REG_CALIB      0x31   // 21 bytes de calibración de fábrica
#define REG_CMD        0x7E

#define CHIP_ID_BMP388 0x50
#define CHIP_ID_BMP390 0x60
#define CMD_SOFT_RESET 0xB6

/* ---------- Configuración ---------- */
#define OSR_VALUE      0x03   // presión x8, temperatura x1 (menos ruido en presión)
#define ODR_VALUE      0x02   // 50 Hz
#define IIR_VALUE      0x04   // filtro IIR coeficiente 3
#define PWR_VALUE      0x33   // presión ON + temperatura ON + modo normal (continuo)

#define I2C_TIMEOUT_MS 10

static uint16_t dev_addr = 0;   // dirección detectada (0 = no encontrado)

/* Calibración ya convertida a decimal (fórmulas del datasheet, sección 9).
 * Se usa double, como la librería oficial de Bosch: con float se pierde
 * precisión en la presión y la altitud saldría con más error. */
static struct {
    double t1, t2, t3;
    double p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11;
} cal;


static bool read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, buf, len, I2C_TIMEOUT_MS) == HAL_OK;
}

static bool write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c1, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, I2C_TIMEOUT_MS) == HAL_OK;
}

/** Prueba una dirección: ¿responde y su CHIP_ID es de un BMP388/390? */
static bool try_address(uint16_t addr)
{
    uint8_t id = 0;
    dev_addr = addr;
    if (!read_regs(REG_CHIP_ID, &id, 1)) return false;
    return id == CHIP_ID_BMP388 || id == CHIP_ID_BMP390;
}

/** Lee los 21 bytes de calibración y los pasa a decimal. */
static bool read_calibration(void)
{
    uint8_t c[21];
    if (!read_regs(REG_CALIB, c, sizeof(c))) return false;

    uint16_t T1  = (uint16_t)(c[1]  << 8 | c[0]);
    uint16_t T2  = (uint16_t)(c[3]  << 8 | c[2]);
    int8_t   T3  = (int8_t)c[4];
    int16_t  P1  = (int16_t)(c[6]  << 8 | c[5]);
    int16_t  P2  = (int16_t)(c[8]  << 8 | c[7]);
    int8_t   P3  = (int8_t)c[9];
    int8_t   P4  = (int8_t)c[10];
    uint16_t P5  = (uint16_t)(c[12] << 8 | c[11]);
    uint16_t P6  = (uint16_t)(c[14] << 8 | c[13]);
    int8_t   P7  = (int8_t)c[15];
    int8_t   P8  = (int8_t)c[16];
    int16_t  P9  = (int16_t)(c[18] << 8 | c[17]);
    int8_t   P10 = (int8_t)c[19];
    int8_t   P11 = (int8_t)c[20];

    cal.t1  = T1 * 256.0;                          // / 2^-8
    cal.t2  = T2 / 1073741824.0;                   // / 2^30
    cal.t3  = T3 / 281474976710656.0;              // / 2^48
    cal.p1  = (P1 - 16384.0) / 1048576.0;          // (P1 - 2^14) / 2^20
    cal.p2  = (P2 - 16384.0) / 536870912.0;        // (P2 - 2^14) / 2^29
    cal.p3  = P3 / 4294967296.0;                   // / 2^32
    cal.p4  = P4 / 137438953472.0;                 // / 2^37
    cal.p5  = P5 * 8.0;                            // / 2^-3
    cal.p6  = P6 / 64.0;                           // / 2^6
    cal.p7  = P7 / 256.0;                          // / 2^8
    cal.p8  = P8 / 32768.0;                        // / 2^15
    cal.p9  = P9 / 281474976710656.0;              // / 2^48
    cal.p10 = P10 / 281474976710656.0;             // / 2^48
    cal.p11 = P11 / 36893488147419103232.0;        // / 2^65
    return true;
}


bool bmp388_init(void)
{
    // 1. Encontrar el sensor en una de sus dos direcciones
    if (!try_address(BMP388_ADDR_LOW) && !try_address(BMP388_ADDR_HIGH)) {
        dev_addr = 0;
        return false;
    }

    // 2. Reset por software para empezar desde un estado conocido
    if (!write_reg(REG_CMD, CMD_SOFT_RESET)) return false;
    HAL_Delay(10);

    // 3. Calibración de fábrica
    if (!read_calibration()) return false;

    // 4. Configurar (antes de encender) y poner en modo continuo
    if (!write_reg(REG_OSR, OSR_VALUE))      return false;
    if (!write_reg(REG_ODR, ODR_VALUE))      return false;
    if (!write_reg(REG_CONFIG, IIR_VALUE))   return false;
    if (!write_reg(REG_PWR_CTRL, PWR_VALUE)) return false;

    // 5. ¿Ha aceptado la configuración?
    uint8_t err = 0;
    if (!read_regs(REG_ERR, &err, 1) || (err & 0x07)) return false;

    HAL_Delay(50);   // esperar a la primera medida
    return true;
}

bool bmp388_read(float *pressure_pa, float *temperature_c)
{
    if (dev_addr == 0) return false;

    uint8_t d[6];
    if (!read_regs(REG_DATA, d, sizeof(d))) return false;

    // Valores en bruto de 24 bits
    double up = (double)((uint32_t)d[2] << 16 | (uint32_t)d[1] << 8 | d[0]);
    double ut = (double)((uint32_t)d[5] << 16 | (uint32_t)d[4] << 8 | d[3]);

    // Temperatura compensada (datasheet, sección 9.2)
    double pd1 = ut - cal.t1;
    double pd2 = pd1 * cal.t2;
    double t   = pd2 + pd1 * pd1 * cal.t3;

    // Presión compensada (datasheet, sección 9.3)
    double t2 = t * t, t3 = t2 * t;
    double po1 = cal.p5 + cal.p6 * t + cal.p7 * t2 + cal.p8 * t3;
    double po2 = up * (cal.p1 + cal.p2 * t + cal.p3 * t2 + cal.p4 * t3);
    double up2 = up * up;
    double po3 = up2 * (cal.p9 + cal.p10 * t) + up2 * up * cal.p11;

    *pressure_pa   = (float)(po1 + po2 + po3);
    *temperature_c = (float)t;
    return true;
}

float bmp388_altitude_m(float pressure_pa, float ground_pa)
{
    if (ground_pa <= 0.0f) return 0.0f;
    return 44330.0f * (1.0f - powf(pressure_pa / ground_pa, 0.1903f));
}
