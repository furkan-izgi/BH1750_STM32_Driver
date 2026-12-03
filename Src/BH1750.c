/**
 * @file    BH1750.c
 * @brief   ROHM BH1750FVI STM32 HAL I2C driver implementation.
 */

#include "BH1750.h"

#include <stdbool.h>
#include <string.h>

static bool bh1750_is_valid_mode(bh1750_mode_t mode)
{
    switch (mode) {
        case BH1750_CONT_H_RES_MODE:
        case BH1750_CONT_H_RES_MODE_2:
        case BH1750_CONT_L_RES_MODE:
        case BH1750_ONE_TIME_H_RES_MODE:
        case BH1750_ONE_TIME_H_RES_MODE_2:
        case BH1750_ONE_TIME_L_RES_MODE:
            return true;
        default:
            return false;
    }
}

static bh1750_status_t bh1750_send_opcode(const bh1750_handle_t *dev, uint8_t opcode)
{
    if ((dev == NULL) || (dev->hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }

    uint32_t timeout = (dev->timeout_ms > 0U) ? dev->timeout_ms : BH1750_DEFAULT_TIMEOUT_MS;
    if (HAL_I2C_Master_Transmit(dev->hi2c, dev->i2c_addr, &opcode, 1U, timeout) != HAL_OK) {
        return BH1750_ERR_COMM;
    }
    return BH1750_OK;
}

bh1750_status_t bh1750_init(bh1750_handle_t *dev, I2C_HandleTypeDef *hi2c,
                            bh1750_addr_t addr, bh1750_mode_t mode)
{
    if ((dev == NULL) || (hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }
    if (((addr != BH1750_ADDR_LOW) && (addr != BH1750_ADDR_HIGH)) || !bh1750_is_valid_mode(mode)) {
        return BH1750_ERR_INVALID_PARAM;
    }

    memset(dev, 0, sizeof(*dev));
    dev->hi2c       = hi2c;
    dev->i2c_addr   = (uint8_t)addr;
    dev->timeout_ms = BH1750_DEFAULT_TIMEOUT_MS;
    dev->mtreg      = BH1750_MTREG_DEFAULT;
    dev->mode       = mode;

    if (HAL_I2C_IsDeviceReady(dev->hi2c, dev->i2c_addr, 2U, dev->timeout_ms) != HAL_OK) {
        return BH1750_ERR_NOT_CONNECTED;
    }

    /* Power on first (RESET and MTreg commands require active Power On state) */
    bh1750_status_t st = bh1750_power_on(dev);
    if (st != BH1750_OK) {
        return st;
    }

    st = bh1750_reset(dev);
    if (st != BH1750_OK) {
        return st;
    }

    st = bh1750_set_mtreg(dev, BH1750_MTREG_DEFAULT);
    if (st != BH1750_OK) {
        return st;
    }

    return bh1750_set_mode(dev, mode);
}

bh1750_status_t bh1750_power_on(bh1750_handle_t *dev)
{
    return bh1750_send_opcode(dev, BH1750_CMD_POWER_ON);
}

bh1750_status_t bh1750_power_down(bh1750_handle_t *dev)
{
    return bh1750_send_opcode(dev, BH1750_CMD_POWER_DOWN);
}

bh1750_status_t bh1750_reset(bh1750_handle_t *dev)
{
    return bh1750_send_opcode(dev, BH1750_CMD_RESET);
}

bh1750_status_t bh1750_set_mode(bh1750_handle_t *dev, bh1750_mode_t mode)
{
    if ((dev == NULL) || (dev->hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }
    if (!bh1750_is_valid_mode(mode)) {
        return BH1750_ERR_INVALID_PARAM;
    }

    bh1750_status_t st = bh1750_send_opcode(dev, (uint8_t)mode);
    if (st != BH1750_OK) {
        return st;
    }

    dev->mode = mode;
    return BH1750_OK;
}

bh1750_status_t bh1750_set_mtreg(bh1750_handle_t *dev, uint8_t mtreg)
{
    if ((dev == NULL) || (dev->hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }
    if ((mtreg < BH1750_MTREG_MIN) || (mtreg > BH1750_MTREG_MAX)) {
        return BH1750_ERR_INVALID_PARAM;
    }

    /* Per datasheet p. 11, send Change Measurement Time High-bit and Low-bit as two opcodes */
    uint8_t high_cmd = (uint8_t)(BH1750_MTREG_HIGH_PREFIX | ((mtreg >> 5) & 0x07U));
    uint8_t low_cmd  = (uint8_t)(BH1750_MTREG_LOW_PREFIX  | (mtreg & 0x1FU));

    bh1750_status_t st = bh1750_send_opcode(dev, high_cmd);
    if (st != BH1750_OK) {
        return st;
    }

    st = bh1750_send_opcode(dev, low_cmd);
    if (st != BH1750_OK) {
        return st;
    }

    dev->mtreg = mtreg;
    return BH1750_OK;
}

uint16_t bh1750_get_measurement_time_ms(const bh1750_handle_t *dev)
{
    if (dev == NULL) {
        return 0U;
    }

    /* Datasheet worst-case conversion time: 180 ms (H-res) or 24 ms (L-res) at MTreg=69 */
    uint32_t base_ms = ((dev->mode == BH1750_CONT_L_RES_MODE) ||
                        (dev->mode == BH1750_ONE_TIME_L_RES_MODE)) ? 24U : 180U;
    uint32_t mtreg   = (dev->mtreg >= BH1750_MTREG_MIN) ? (uint32_t)dev->mtreg : (uint32_t)BH1750_MTREG_DEFAULT;

    return (uint16_t)(((base_ms * mtreg) + (BH1750_MTREG_DEFAULT - 1U)) / BH1750_MTREG_DEFAULT);
}

bh1750_status_t bh1750_parse_raw_lux(bh1750_handle_t *dev, const uint8_t raw[2], float *lux_out)
{
    if ((dev == NULL) || (raw == NULL)) {
        return BH1750_ERR_NULL;
    }

    uint16_t counts = (uint16_t)(((uint16_t)raw[0] << 8) | (uint16_t)raw[1]);
    float divisor   = ((dev->mode == BH1750_CONT_H_RES_MODE_2) ||
                       (dev->mode == BH1750_ONE_TIME_H_RES_MODE_2))
                          ? BH1750_LUX_DIVISOR_HRES2
                          : BH1750_LUX_DIVISOR_STD;
    float mt_scale  = (float)BH1750_MTREG_DEFAULT /
                      (float)((dev->mtreg >= BH1750_MTREG_MIN) ? dev->mtreg : BH1750_MTREG_DEFAULT);

    float lux       = ((float)counts / divisor) * mt_scale;
    dev->raw_counts = counts;
    dev->lux        = lux;

    if (lux_out != NULL) {
        *lux_out = lux;
    }
    return BH1750_OK;
}

bh1750_status_t bh1750_read_lux(bh1750_handle_t *dev, float *lux_out)
{
    if ((dev == NULL) || (dev->hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }

    uint32_t timeout = (dev->timeout_ms > 0U) ? dev->timeout_ms : BH1750_DEFAULT_TIMEOUT_MS;
    if (HAL_I2C_Master_Receive(dev->hi2c, dev->i2c_addr, dev->raw_buf, 2U, timeout) != HAL_OK) {
        return BH1750_ERR_COMM;
    }

    return bh1750_parse_raw_lux(dev, dev->raw_buf, lux_out);
}

bh1750_status_t bh1750_read_raw_it(bh1750_handle_t *dev)
{
    if ((dev == NULL) || (dev->hi2c == NULL)) {
        return BH1750_ERR_NULL;
    }

    if (HAL_I2C_Master_Receive_IT(dev->hi2c, dev->i2c_addr, dev->raw_buf, 2U) != HAL_OK) {
        return BH1750_ERR_COMM;
    }
    return BH1750_OK;
}
