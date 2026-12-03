#ifndef HAL_MOCK_H_
#define HAL_MOCK_H_

#include <stdint.h>

typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

typedef struct { int dummy; } I2C_HandleTypeDef;

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint32_t trials, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Receive_IT(I2C_HandleTypeDef *hi2c, uint16_t dev_addr, uint8_t *p_data, uint16_t size);

void mock_reset(void);
void mock_set_ready_status(HAL_StatusTypeDef st);
void mock_set_comm_status(HAL_StatusTypeDef st);
void mock_set_raw_counts(uint16_t counts);
uint32_t mock_get_tx_count(void);
uint8_t mock_get_tx_byte(uint32_t index);

#endif /* HAL_MOCK_H_ */
