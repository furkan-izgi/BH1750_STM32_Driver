#include "hal_mock.h"

#include <stddef.h>
#include <string.h>

static HAL_StatusTypeDef s_ready_st = HAL_OK;
static HAL_StatusTypeDef s_comm_st  = HAL_OK;
static uint8_t s_rx_bytes[2];
static uint8_t s_tx_log[64];
static uint32_t s_tx_count = 0U;

void mock_reset(void)
{
    s_ready_st = HAL_OK;
    s_comm_st  = HAL_OK;
    s_rx_bytes[0] = 0U;
    s_rx_bytes[1] = 0U;
    memset(s_tx_log, 0, sizeof(s_tx_log));
    s_tx_count = 0U;
}

void mock_set_ready_status(HAL_StatusTypeDef st) { s_ready_st = st; }
void mock_set_comm_status(HAL_StatusTypeDef st) { s_comm_st = st; }

void mock_set_raw_counts(uint16_t counts)
{
    s_rx_bytes[0] = (uint8_t)(counts >> 8);
    s_rx_bytes[1] = (uint8_t)(counts & 0xFFU);
}

uint32_t mock_get_tx_count(void) { return s_tx_count; }
uint8_t mock_get_tx_byte(uint32_t index) { return (index < 64U) ? s_tx_log[index] : 0U; }

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint32_t trials, uint32_t timeout)
{
    (void)hi2c; (void)dev_addr; (void)trials; (void)timeout;
    return s_ready_st;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size, uint32_t timeout)
{
    (void)hi2c; (void)dev_addr; (void)timeout;
    if ((s_comm_st != HAL_OK) || (p_data == NULL) || (size == 0U)) { return HAL_ERROR; }
    for (uint16_t i = 0U; i < size; i++) {
        if (s_tx_count < 64U) {
            s_tx_log[s_tx_count] = p_data[i];
        }
        s_tx_count++;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size, uint32_t timeout)
{
    (void)hi2c; (void)dev_addr; (void)timeout;
    if ((s_comm_st != HAL_OK) || (p_data == NULL) || (size != 2U)) { return HAL_ERROR; }
    p_data[0] = s_rx_bytes[0];
    p_data[1] = s_rx_bytes[1];
    return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive_IT(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size)
{
    return HAL_I2C_Master_Receive(hi2c, dev_addr, p_data, size, 0U);
}
