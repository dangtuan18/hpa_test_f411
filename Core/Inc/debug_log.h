/*
 * debug_log.h
 *
 *  Created on: May 8, 2026
 *      Author: vtx
 */

#ifndef INC_DEBUG_LOG_H_
#define INC_DEBUG_LOG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

/**
  * @brief  Log a message via USART2 / ST-Link VCP (blocking)
  * @param  msg: Null-terminated string message
  * @retval None
  */
void Debug_Log(const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* INC_DEBUG_LOG_H_ */
