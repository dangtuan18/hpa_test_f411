/*
 * ad7992.c — simulated driver for F411 test build
 *
 * Real AD7992 requires I2C + CONVST pulse timing.
 * On F411 Nucleo the hardware is not present; functions return fixed mid-scale
 * ADC values (2048 / 4095) so telemetry shows a plausible RF power reading.
 * Replace with the real implementation once hardware is available.
 */

#include "ad7992.h"
#include "config.h"
#include "debug_log.h"
#include "dwt_delay.h"

extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c3;

/* Simulated mid-scale reading: ~2048 raw ≈ mid-range power */
#define AD7992_FAKE_VALUE  2048U

HAL_StatusTypeDef ad7992_init(I2C_HandleTypeDef *hi2c, uint8_t devAddr)
{
    (void)hi2c;
    (void)devAddr;
    return HAL_OK;
}

HAL_StatusTypeDef ad7992_read(I2C_HandleTypeDef *hi2c,
                               uint8_t devAddr,
                               GPIO_TypeDef *convstPort,
                               uint16_t convstPin,
                               GPIO_TypeDef *alertPort,
                               uint16_t alertPin,
                               uint16_t *result)
{
    (void)hi2c;
    (void)devAddr;
    (void)convstPort;
    (void)convstPin;
    (void)alertPort;
    (void)alertPin;

    *result = AD7992_FAKE_VALUE;
    return HAL_OK;
}

HAL_StatusTypeDef rfout_read(uint16_t *result)
{
    *result = AD7992_FAKE_VALUE;
    return HAL_OK;
}

HAL_StatusTypeDef rfin_read(uint16_t *result)
{
    *result = AD7992_FAKE_VALUE;
    return HAL_OK;
}
