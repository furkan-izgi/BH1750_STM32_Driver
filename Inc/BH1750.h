/**
 * @file    BH1750.h
 * @brief   Modular STM32 HAL I2C driver for the ROHM BH1750FVI digital ambient light sensor.
 * @note    Implements exact opcode-based I2C framing (Master_Transmit / Master_Receive),
 *          measurement-time (MTreg) sensitivity scaling, H-Res Mode 2 (0.5 lx) scaling,
 *          and non-blocking interrupt (IT) acquisition.
 *          Datasheet: ROHM BH1750FVI Technical Note.
 */

#ifndef BH1750_H_
#define BH1750_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

#ifdef BH1750_HOST_TEST
#include "hal_mock.h"
#else
#include "main.h"
#endif

/* Sensor constants */
#define BH1750_DEFAULT_TIMEOUT_MS       (100U)
#define BH1750_LUX_DIVISOR_STD          (1.2f)
#define BH1750_LUX_DIVISOR_HRES2        (2.4f)

/* Instruction set opcodes (BH1750FVI Datasheet, p. 5) */
#define BH1750_CMD_POWER_DOWN           (0x00U)
#define BH1750_CMD_POWER_ON             (0x01U)
#define BH1750_CMD_RESET                (0x07U)

/* Measurement Time Register (MTreg) constants (Datasheet, p. 11) */
#define BH1750_MTREG_DEFAULT            (69U)
#define BH1750_MTREG_MIN                (31U)
#define BH1750_MTREG_MAX                (254U)
#define BH1750_MTREG_HIGH_PREFIX        (0x40U)
#define BH1750_MTREG_LOW_PREFIX         (0x60U)

typedef enum {
    BH1750_OK = 0,
    BH1750_ERR_NULL,
    BH1750_ERR_NOT_CONNECTED,
    BH1750_ERR_COMM,
    BH1750_ERR_INVALID_PARAM
} bh1750_status_t;

/* 8-bit shifted I2C addresses expected by STM32 HAL (Datasheet, p. 10) */
typedef enum {
    BH1750_ADDR_LOW  = (0x23U << 1), /* ADDR < 0.3 * VCC -> 0x46 */
    BH1750_ADDR_HIGH = (0x5CU << 1)  /* ADDR >= 0.7 * VCC -> 0xB8 */
} bh1750_addr_t;

typedef enum {
    BH1750_CONT_H_RES_MODE     = 0x10U, /* 1 lx resolution, ~120 ms */
    BH1750_CONT_H_RES_MODE_2   = 0x11U, /* 0.5 lx resolution, ~120 ms */
    BH1750_CONT_L_RES_MODE     = 0x13U, /* 4 lx resolution, ~16 ms */
    BH1750_ONE_TIME_H_RES_MODE   = 0x20U,
    BH1750_ONE_TIME_H_RES_MODE_2 = 0x21U,
    BH1750_ONE_TIME_L_RES_MODE   = 0x23U
} bh1750_mode_t;

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t            i2c_addr;
    uint32_t           timeout_ms;
    bh1750_mode_t      mode;
    uint8_t            mtreg;
    uint8_t            raw_buf[2];
    uint16_t           raw_counts;
    float              lux;
} bh1750_handle_t;

bh1750_status_t bh1750_init(bh1750_handle_t *dev, I2C_HandleTypeDef *hi2c,
                            bh1750_addr_t addr, bh1750_mode_t mode);
bh1750_status_t bh1750_power_on(bh1750_handle_t *dev);
bh1750_status_t bh1750_power_down(bh1750_handle_t *dev);
bh1750_status_t bh1750_reset(bh1750_handle_t *dev);
bh1750_status_t bh1750_set_mode(bh1750_handle_t *dev, bh1750_mode_t mode);
bh1750_status_t bh1750_set_mtreg(bh1750_handle_t *dev, uint8_t mtreg);

uint16_t        bh1750_get_measurement_time_ms(const bh1750_handle_t *dev);
bh1750_status_t bh1750_read_lux(bh1750_handle_t *dev, float *lux_out);
bh1750_status_t bh1750_read_raw_it(bh1750_handle_t *dev);
bh1750_status_t bh1750_parse_raw_lux(bh1750_handle_t *dev, const uint8_t raw[2], float *lux_out);

#ifdef __cplusplus
}
#endif

#endif /* BH1750_H_ */
