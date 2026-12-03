#include "main.h"
#include "BH1750.h"

extern I2C_HandleTypeDef hi2c1;
static bh1750_handle_t s_light;
static volatile uint8_t s_bh1750_rx_done = 0U;

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == s_light.hi2c) {
        s_bh1750_rx_done = 1U;
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_I2C1_Init();

    if (bh1750_init(&s_light, &hi2c1, BH1750_ADDR_LOW, BH1750_CONT_H_RES_MODE) != BH1750_OK) {
        Error_Handler();
    }

    /* Wait for the first conversion window to complete */
    HAL_Delay(bh1750_get_measurement_time_ms(&s_light));

    while (1) {
        s_bh1750_rx_done = 0U;
        if (bh1750_read_raw_it(&s_light) == BH1750_OK) {
            while (s_bh1750_rx_done == 0U) {
                __WFI();
            }
            float lux = 0.0f;
            (void)bh1750_parse_raw_lux(&s_light, s_light.raw_buf, &lux);
        }

        HAL_Delay(200U);
    }
}
