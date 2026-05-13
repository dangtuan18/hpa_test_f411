/*
 * nct75.h
 *
 *  Created on: May 8, 2026
 *      Author: vtx
 */

#ifndef INC_NCT75_H_
#define INC_NCT75_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

/**
  * @brief  Read temperature from NCT75
  * @param  temperatureC: Pointer to store temperature in Celsius
  * @retval HAL status
  * @note   Simple 2-byte register read, 12-bit temperature conversion
  */
HAL_StatusTypeDef nct75_read(float *temperatureC);

#ifdef __cplusplus
}
#endif

#endif /* INC_NCT75_H_ */
