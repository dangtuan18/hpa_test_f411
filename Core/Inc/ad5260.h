/*
 * ad5260.h
 *
 *  Created on: May 5, 2026
 *      Author: vtx
 */

#ifndef INC_AD5260_H_
#define INC_AD5260_H_

#include "stm32f4xx_hal.h"
#include "main.h"

/**
  * @brief  Write wiper value to AD5260 (fake: only toggles CS, no SPI transfer)
  * @param  hspi: unused (pass NULL) — SPI not available on F411 test build
  * @param  csPort: CS GPIO port
  * @param  csPin: CS GPIO pin
  * @param  wiperValue: Wiper value (0-255)
  * @retval HAL_OK always
  */
HAL_StatusTypeDef AD5260_Write(void *hspi,
                                GPIO_TypeDef *csPort,
                                uint16_t csPin,
                                uint8_t wiperValue);

HAL_StatusTypeDef AD5260_Write_Retry(void *hspi,
                                      GPIO_TypeDef *csPort,
                                      uint16_t csPin,
                                      uint8_t wiperValue);

#endif /* INC_AD5260_H_ */
