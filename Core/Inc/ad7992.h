/*
 * ad7992.h
 *
 *  Created on: May 7, 2026
 *      Author: vtx
 */

#ifndef INC_AD7992_H_
#define INC_AD7992_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "main.h"

/**
  * @brief  Config AD7992 run Single Channel Mode (VIN1 input, VIN2 = VREF)
  */
HAL_StatusTypeDef ad7992_init(I2C_HandleTypeDef *hi2c, uint8_t devAddr);

/**
  * @brief  Read from AD7992 ADC
  * @param  hi2c: I2C handle
  * @param  devAddr: Device I2C address
  * @param  convstPort: CONVST GPIO port
  * @param  convstPin: CONVST GPIO pin
  * @param  alertPort: ALERT GPIO port (unused but kept for consistency)
  * @param  alertPin: ALERT GPIO pin (unused but kept for consistency)
  * @param  result: Pointer to store channel 0 value (12-bit, 0-4095)
  * @retval HAL status
  * @note   Protocol: Pull CONVST low to trigger, wait for conversion (2µs typ), read via I2C
  *         VIN2/REFIN connected to +5V as reference, only channel 1 is used
  */
HAL_StatusTypeDef ad7992_read(I2C_HandleTypeDef *hi2c,
                                      uint8_t devAddr,
                                      GPIO_TypeDef *convstPort,
                                      uint16_t convstPin,
                                      GPIO_TypeDef *alertPort,
                                      uint16_t alertPin,
                                      uint16_t *result);

/**
  * @brief  Read RF_OUT power from AD7992 on I2C1
  * @param  ch0: Pointer to store channel 0 value
  * @param  ch1: Pointer to store channel 1 value
  * @retval HAL status
  */
HAL_StatusTypeDef rfout_read(uint16_t *result);

/**
  * @brief  Read RF_IN power from AD7992 on I2C3
  * @param  ch0: Pointer to store channel 0 value
  * @param  ch1: Pointer to store channel 1 value
  * @retval HAL status
  */
HAL_StatusTypeDef rfin_read(uint16_t *result);

#ifdef __cplusplus
}
#endif

#endif /* INC_AD7992_H_ */
