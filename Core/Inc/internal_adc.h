/*
 * internal_adc.h
 *
 * F411 test build: ADC2/ADC3 from F429 are replaced by pre-filled fake buffers.
 * The buffer layout and index constants are preserved so all callers compile unchanged.
 */

#ifndef INC_INTERNAL_ADC_H_
#define INC_INTERNAL_ADC_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* Buffer sizes — same as F429 (ADC2=4 ch positive rails, ADC3=7 ch neg voltages) */
#define ADC2_NUM_CHANNELS  4
#define ADC3_NUM_CHANNELS  7

/* DMA buffers — filled with simulated values by ADC_Start_DMA_MultiChannel() */
extern volatile uint16_t g_adc2_buffer[ADC2_NUM_CHANNELS];
extern volatile uint16_t g_adc3_buffer[ADC3_NUM_CHANNELS];

/* ADC2 indices — positive supply rails */
#define IDX_40V_FT     0
#define IDX_5V         1
#define IDX_40VIN      2
#define IDX_28V        3

/* ADC3 indices — negative gate voltages */
#define IDX_HMC996_VNEG          0
#define IDX_CMPA601C025F_VNEG    1
#define IDX_CGHV96100F2_VNEG     2
#define IDX_CGHV96130F_VNEG      3
#define IDX_CGHV96130F_2_VNEG    4
#define IDX_CGHV96130F_3_VNEG    5
#define IDX_CGHV96130F_4_VNEG    6

/**
  * @brief  Fill fake ADC buffers with safe representative values.
  *         No real ADC/DMA started — F411 single-ADC migration uses simulation.
  */
void ADC_Start_DMA_MultiChannel(void);

/**
  * @brief  Convert raw ADC code to voltage: V = raw * scale + offset
  */
float ADC_ConvertToVoltage(uint16_t raw, float scale, float offset);

#ifdef __cplusplus
}
#endif

#endif /* INC_INTERNAL_ADC_H_ */
