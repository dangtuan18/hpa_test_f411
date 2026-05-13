/*
 * nct75.c — simulated driver for F411 test build
 *
 * NCT75 communicates over I2C2 (PB10/PB3).
 * Hardware not present on Nucleo; always returns 25.0 °C.
 * Replace with the real implementation when hardware is available.
 */

#include "nct75.h"
#include "config.h"
#include "debug_log.h"

extern I2C_HandleTypeDef hi2c2;

HAL_StatusTypeDef nct75_read(float *temperatureC)
{
    (void)hi2c2;
    *temperatureC = 25.0f;
    return HAL_OK;
}
