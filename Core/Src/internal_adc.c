/*
 * internal_adc.c — simulated ADC for F411 test build
 *
 * F429 used ADC2 (4 ch, positive rails) + ADC3 (7 ch, negative gates) with DMA.
 * F411 has only ADC1; real ADC not added to save pin budget.
 * This file pre-fills both buffers with safe, representative values so the
 * state machine progresses normally and telemetry shows plausible numbers.
 *
 * Fake values chosen so check_vneg_all() returns 1 on power-up:
 *   HMC996   : raw=1655 → -3.0 V  (range -5.0 to -0.5 V ✓)
 *   Others   : raw=2481 → -3.0 V  (range -5.0 to -2.0 V ✓)
 * Positive rails at nominal:
 *   40V_FT/IN: raw=2008 → ~34 V
 *   5V        : raw=2537 → ~5.1 V
 *   28V       : raw=2482 → ~28 V
 */

#include "internal_adc.h"
#include "main.h"

volatile uint16_t g_adc2_buffer[ADC2_NUM_CHANNELS] = {0};
volatile uint16_t g_adc3_buffer[ADC3_NUM_CHANNELS] = {0};

void ADC_Start_DMA_MultiChannel(void)
{
    /* --- Fake ADC3: negative gate voltages --- */
    /* HMC996: V = raw * (1.5*3.3/4095) - 5.0  →  raw=1655 ≈ -3.0 V */
    g_adc3_buffer[IDX_HMC996_VNEG]       = 1655U;
    /* All others: V = raw * (3.3/4095) - 5.0  →  raw=2481 ≈ -3.0 V */
    g_adc3_buffer[IDX_CMPA601C025F_VNEG] = 2481U;
    g_adc3_buffer[IDX_CGHV96100F2_VNEG]  = 2481U;
    g_adc3_buffer[IDX_CGHV96130F_VNEG]   = 2481U;
    g_adc3_buffer[IDX_CGHV96130F_2_VNEG] = 2481U;
    g_adc3_buffer[IDX_CGHV96130F_3_VNEG] = 2481U;
    g_adc3_buffer[IDX_CGHV96130F_4_VNEG] = 2481U;

    /* --- Fake ADC2: positive supply rails --- */
    /* 40V_FT / 40VIN: V = raw * (21*3.3/4095)  →  raw=2008 ≈ 34.0 V */
    g_adc2_buffer[IDX_40V_FT] = 2008U;
    g_adc2_buffer[IDX_40VIN]  = 2008U;
    /* 5V rail: V = raw * (2.5*3.3/4095)         →  raw=2537 ≈ 5.1 V  */
    g_adc2_buffer[IDX_5V]     = 2537U;
    /* 28V rail: V = raw * (14*3.3/4095)          →  raw=2482 ≈ 28.0 V */
    g_adc2_buffer[IDX_28V]    = 2482U;
}

float ADC_ConvertToVoltage(uint16_t raw, float scale, float offset)
{
    return (raw * scale) + offset;
}
