#include "BH1750.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_init_opcode_sequence(void)
{
    mock_reset();
    I2C_HandleTypeDef hi2c = {0};
    bh1750_handle_t dev;

    assert(BH1750_ADDR_LOW == 0x46U);
    assert(BH1750_ADDR_HIGH == 0xB8U);
    assert(bh1750_init(&dev, &hi2c, BH1750_ADDR_LOW, BH1750_CONT_H_RES_MODE) == BH1750_OK);

    /* Expected exact opcode order: POWER_ON (0x01), RESET (0x07), MTreg(69)=0x42,0x65, MODE (0x10) */
    assert(mock_get_tx_count() == 5U);
    assert(mock_get_tx_byte(0U) == BH1750_CMD_POWER_ON);
    assert(mock_get_tx_byte(1U) == BH1750_CMD_RESET);
    assert(mock_get_tx_byte(2U) == 0x42U); /* 0x40 | (69 >> 5) */
    assert(mock_get_tx_byte(3U) == 0x65U); /* 0x60 | (69 & 0x1F) */
    assert(mock_get_tx_byte(4U) == BH1750_CONT_H_RES_MODE);
    assert(bh1750_get_measurement_time_ms(&dev) == 180U);
}

static void test_lux_scaling_modes_and_mtreg(void)
{
    mock_reset();
    I2C_HandleTypeDef hi2c = {0};
    bh1750_handle_t dev;
    float lux = 0.0f;

    assert(bh1750_init(&dev, &hi2c, BH1750_ADDR_LOW, BH1750_CONT_H_RES_MODE) == BH1750_OK);

    /* Standard H-Res Mode at default MTreg=69: 1200 / 1.2 = 1000.0 lx */
    mock_set_raw_counts(1200U);
    assert(bh1750_read_lux(&dev, &lux) == BH1750_OK);
    assert(fabsf(lux - 1000.0f) < 0.01f);

    /* H-Res Mode 2 (0.5 lx resolution): 1200 / 2.4 = 500.0 lx */
    assert(bh1750_set_mode(&dev, BH1750_CONT_H_RES_MODE_2) == BH1750_OK);
    assert(bh1750_read_lux(&dev, &lux) == BH1750_OK);
    assert(fabsf(lux - 500.0f) < 0.01f);

    /* Custom sensitivity MTreg = 138 (2x integration time) in H-Res Mode: (2400 / 1.2) * (69 / 138) = 1000.0 lx */
    assert(bh1750_set_mtreg(&dev, 138U) == BH1750_OK);
    assert(bh1750_set_mode(&dev, BH1750_CONT_H_RES_MODE) == BH1750_OK);
    assert(bh1750_get_measurement_time_ms(&dev) == 360U);
    mock_set_raw_counts(2400U);
    assert(bh1750_read_lux(&dev, &lux) == BH1750_OK);
    assert(fabsf(lux - 1000.0f) < 0.01f);

    /* Non-blocking IT receive + parse */
    assert(bh1750_read_raw_it(&dev) == BH1750_OK);
    assert(bh1750_parse_raw_lux(&dev, dev.raw_buf, &lux) == BH1750_OK);
    assert(fabsf(lux - 1000.0f) < 0.01f);
}

static void test_error_paths(void)
{
    mock_reset();
    I2C_HandleTypeDef hi2c = {0};
    bh1750_handle_t dev;

    assert(bh1750_init(NULL, &hi2c, BH1750_ADDR_LOW, BH1750_CONT_H_RES_MODE) == BH1750_ERR_NULL);
    assert(bh1750_init(&dev, &hi2c, (bh1750_addr_t)0x99U, BH1750_CONT_H_RES_MODE) == BH1750_ERR_INVALID_PARAM);
    assert(bh1750_init(&dev, &hi2c, BH1750_ADDR_LOW, (bh1750_mode_t)0xFFU) == BH1750_ERR_INVALID_PARAM);

    mock_set_ready_status(HAL_TIMEOUT);
    assert(bh1750_init(&dev, &hi2c, BH1750_ADDR_HIGH, BH1750_CONT_L_RES_MODE) == BH1750_ERR_NOT_CONNECTED);

    mock_set_ready_status(HAL_OK);
    assert(bh1750_init(&dev, &hi2c, BH1750_ADDR_HIGH, BH1750_CONT_L_RES_MODE) == BH1750_OK);
    assert(bh1750_get_measurement_time_ms(&dev) == 24U);
    assert(bh1750_set_mtreg(&dev, 30U) == BH1750_ERR_INVALID_PARAM);
    assert(bh1750_set_mtreg(&dev, 255U) == BH1750_ERR_INVALID_PARAM);
    assert(bh1750_power_down(&dev) == BH1750_OK);
}

int main(void)
{
    test_init_opcode_sequence();
    test_lux_scaling_modes_and_mtreg();
    test_error_paths();
    printf("BH1750 unit tests passed (3/3).\n");
    return 0;
}
