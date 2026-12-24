#include "bno055.h"
#include "main.h"    // IMU_RST_Pin, IMU_RST_GPIO_Port
#include "i2c.h"     // hi2c1
#include <math.h>    // sqrtf

/* ---------- Direcciones I2C posibles (pin ADR a GND = 0x28, a VCC = 0x29) ---------- */
#define BNO055_ADDR_LOW    (0x28 << 1)   // la HAL usa la dirección desplazada 1 bit
#define BNO055_ADDR_HIGH   (0x29 << 1)

/* ---------- Registros (página 0) ---------- */
#define REG_CHIP_ID     0x00   // vale 0xA0
#define REG_PAGE_ID     0x07
#define REG_GYRO        0x14   // 6 bytes: velocidad angular X, Y, Z
#define REG_EULER       0x1A   // 6 bytes: yaw (heading), roll, pitch
#define REG_LIN_ACCEL   0x28   // 6 bytes: aceleración sin gravedad; detrás (0x2E), 6 de gravedad
#define REG_CALIB_STAT  0x35
#define REG_UNIT_SEL    0x3B
#define REG_OPR_MODE    0x3D
#define REG_PWR_MODE    0x3E

#define CHIP_ID_BNO055  0xA0

#define MODE_CONFIG     0x00
#define MODE_NDOF       0x0C   // fusión de los 9 ejes
#define PWR_NORMAL      0x00
#define UNITS_DEFAULT   0x00   // m/s², grados, °C, orientación "Windows"

#define EULER_LSB_PER_DEG  16.0f   // 1 grado = 16 cuentas
#define GYRO_LSB_PER_DPS   16.0f   // 1 °/s = 16 cuentas
#define ACCEL_LSB_PER_MS2  100.0f  // 1 m/s² = 100 cuentas
#define MIN_GRAVITY_MS2    8.0f    // por debajo, la fusión aún no da un vector válido
#define I2C_TIMEOUT_MS     10

static uint16_t dev_addr = 0;   // dirección detectada (0 = no encontrado)


static bool read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, buf, len, I2C_TIMEOUT_MS) == HAL_OK;
}

static bool write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c1, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, I2C_TIMEOUT_MS) == HAL_OK;
}

/** Prueba una dirección: ¿responde y su CHIP_ID es de un BNO055? */
static bool try_address(uint16_t addr)
{
    uint8_t id = 0;
    dev_addr = addr;
    if (!read_regs(REG_CHIP_ID, &id, 1)) return false;
    return id == CHIP_ID_BNO055;
}


bool bno055_init(void)
{
    // 1. Reset por hardware (el pin RST es activo a nivel bajo)
    HAL_GPIO_WritePin(IMU_RST_GPIO_Port, IMU_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(IMU_RST_GPIO_Port, IMU_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(700);   // el BNO055 tarda ~650 ms en arrancar

    // 2. Encontrar el sensor en una de sus dos direcciones
    if (!try_address(BNO055_ADDR_LOW) && !try_address(BNO055_ADDR_HIGH)) {
        dev_addr = 0;
        return false;
    }

    // 3. Configurar (solo se puede en modo CONFIG)
    if (!write_reg(REG_OPR_MODE, MODE_CONFIG)) return false;
    HAL_Delay(25);
    if (!write_reg(REG_PAGE_ID, 0))             return false;
    if (!write_reg(REG_PWR_MODE, PWR_NORMAL))   return false;
    if (!write_reg(REG_UNIT_SEL, UNITS_DEFAULT)) return false;

    // 4. Empezar a fusionar los sensores
    if (!write_reg(REG_OPR_MODE, MODE_NDOF)) return false;
    HAL_Delay(20);
    return true;
}

bool bno055_read(float *pitch, float *roll, float *yaw)
{
    if (dev_addr == 0) return false;

    uint8_t d[6];
    if (!read_regs(REG_EULER, d, sizeof(d))) return false;

    // Cada ángulo son 2 bytes con signo (primero el byte bajo)
    int16_t h = (int16_t)(d[1] << 8 | d[0]);   // heading = yaw
    int16_t r = (int16_t)(d[3] << 8 | d[2]);
    int16_t p = (int16_t)(d[5] << 8 | d[4]);

    *yaw   = h / EULER_LSB_PER_DEG;
    *roll  = r / EULER_LSB_PER_DEG;
    *pitch = p / EULER_LSB_PER_DEG;
    return true;
}

bool bno055_read_gyro(float *rate_dps)
{
    if (dev_addr == 0) return false;

    uint8_t d[6];
    if (!read_regs(REG_GYRO, d, sizeof(d))) return false;

    float sum = 0.0f;
    for (int i = 0; i < 3; i++) {
        float w = (int16_t)(d[2 * i + 1] << 8 | d[2 * i]) / GYRO_LSB_PER_DPS;
        sum += w * w;
    }
    *rate_dps = sqrtf(sum);
    return true;
}

bool bno055_read_vertical_accel(float *accel_up_ms2)
{
    if (dev_addr == 0) return false;

    uint8_t d[12];    // aceleración lineal X,Y,Z y gravedad X,Y,Z, en una sola lectura
    if (!read_regs(REG_LIN_ACCEL, d, sizeof(d))) return false;

    float v[6];
    for (int i = 0; i < 6; i++) {
        v[i] = (int16_t)(d[2 * i + 1] << 8 | d[2 * i]) / ACCEL_LSB_PER_MS2;
    }

    float g = sqrtf(v[3] * v[3] + v[4] * v[4] + v[5] * v[5]);
    if (g < MIN_GRAVITY_MS2) return false;

    *accel_up_ms2 = (v[0] * v[3] + v[1] * v[4] + v[2] * v[5]) / g;
    return true;
}

bool bno055_calibration(uint8_t *sys, uint8_t *gyro, uint8_t *accel, uint8_t *mag)
{
    if (dev_addr == 0) return false;

    uint8_t c;
    if (!read_regs(REG_CALIB_STAT, &c, 1)) return false;

    // 2 bits cada uno: SYS | GYR | ACC | MAG
    *sys   = (c >> 6) & 0x03;
    *gyro  = (c >> 4) & 0x03;
    *accel = (c >> 2) & 0x03;
    *mag   =  c       & 0x03;
    return true;
}
