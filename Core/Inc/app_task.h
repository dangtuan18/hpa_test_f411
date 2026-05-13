/*
 * app_task.h
 *
 *  Created on: May 11, 2026
 *      Author: vtx
 */

#ifndef INC_APP_TASK_H_
#define INC_APP_TASK_H_

/**
 ******************************************************************************
 * @file    app_task.h
 * @brief   Main application task — state machine, monitoring, auto-tune,
 *          KDCS protocol handling, telemetry
 ******************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "kdcs_protocol.h"

/**
 * @brief  Initialize application: peripherals, parser, UART RX interrupt
 */
void App_Init(void);

/**
 * @brief  Main application task — call from while(1) in main.c
 */
void App_Task(void);

/**
 * @brief  Apply Vneg targets for all PAs (called by KDCS handler after CONFIRM)
 * @param  p: Pointer to KDCS_SetVneg_t containing D-values and apply_mask
 */
void App_Apply_VnegTargets(const KDCS_SetVneg_t *p);

#ifdef __cplusplus
}
#endif

#endif /* INC_APP_TASK_H_ */
