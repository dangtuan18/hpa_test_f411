/**
  ******************************************************************************
  * @file    rf_power.h
  * @brief   RF Power measurement and dBm conversion
  ******************************************************************************
  */

#ifndef RF_POWER_H
#define RF_POWER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* =========================================================
 * Sparse calibration table (same binary layout as KDCS_CalibAll_t,
 * defined here so rf_power.h stays independent of kdcs_protocol.h)
 * ========================================================= */
#define RF_PIN_POINTS   9
#define RF_POUT_POINTS  15

typedef struct __attribute__((packed)) {
    int16_t  dbm_x10;   /* Power × 10, e.g. -100 = -10.0 dBm */
    uint16_t adc;       /* Raw 12-bit ADC value at this power  */
} RF_CalibPoint_t;

typedef struct __attribute__((packed)) {
    RF_CalibPoint_t pin[RF_PIN_POINTS];    /* 36 bytes — RF_IN  */
    RF_CalibPoint_t pout[RF_POUT_POINTS];  /* 60 bytes — RF_OUT */
} RF_CalibAll_t;                           /* 96 bytes total    */

/* =========================================================
 * Basic hardware parameters (resistor dividers, Vref)
 * Same binary layout as KDCS_BasicParams_t — kept independent of
 * kdcs_protocol.h to avoid circular includes.
 * ========================================================= */
typedef struct __attribute__((packed)) {
    uint16_t vref_mv;          /* Vref in mV, e.g. 3300                   */
    uint16_t r40vin_upper;     /* R_upper of 40V_IN divider (Ω)           */
    uint16_t r40vin_lower;     /* R_lower of 40V_IN divider (Ω)           */
    uint16_t scale_40vin;      /* reserved / integer scale factor         */
    uint16_t r40vft_upper;     /* R_upper of 40V_FT divider (Ω)           */
    uint16_t r40vft_lower;     /* R_lower of 40V_FT divider (Ω)           */
    uint16_t scale_40vft;
    uint16_t r28v_upper;
    uint16_t r28v_lower;
    uint16_t scale_28v;
    uint16_t r5v_upper;
    uint16_t r5v_lower;
    uint16_t scale_5v;
    uint16_t temp_scale;       /* e.g. 100                                */
} RF_BasicParams_t;            /* 28 bytes                                */

/* =========================================================
 * Wiper + Vneg target persistent state (7 PAs)
 * ========================================================= */
#define RF_PA_COUNT  7

typedef struct __attribute__((packed)) {
    uint8_t wipers[RF_PA_COUNT]; /* AD5260 D-values (0–255) per PA          */
    uint8_t _pad;
    float   targets[RF_PA_COUNT];/* Vneg targets (V) per PA                 */
} RF_WiperData_t;               /* 8 + 28 = 36 bytes                        */

/**
  * @brief  Initialize RF power module (load calibration from EEPROM)
  * @retval 0 on success, -1 if no calibration data (using defaults)
  */
int RF_Power_Init(void);

/**
  * @brief  Get RF_IN power in dBm
  * @param  adc_raw: Raw 12-bit ADC value from AD7992
  * @retval Power in dBm
  */
float RF_Power_GetRfInDbm(uint16_t adc_raw);

/**
  * @brief  Get RF_OUT power in dBm
  * @param  adc_raw: Raw 12-bit ADC value from AD7992
  * @retval Power in dBm
  */
float RF_Power_GetRfOutDbm(uint16_t adc_raw);

/**
  * @brief  Set all calibration points and rebuild 256-entry lookup tables
  *         via piecewise linear interpolation between sparse points.
  *         Call RF_Power_SaveCalibration() to persist to flash.
  */
void RF_Power_SetCalibAll(const RF_CalibAll_t *cal);

/**
  * @brief  Read back the stored sparse calibration points (from RAM)
  * @param  cal: output buffer — zeroed if not yet stored
  */
void RF_Power_GetCalibAll(RF_CalibAll_t *cal);

/**
  * @brief  Save wiper D-values and Vneg targets to RAM
  * @param  wipers:  uint8_t[RF_PA_COUNT]
  * @param  targets: float[RF_PA_COUNT]
  * @note   Call RF_Power_SaveCalibration() to persist to flash
  */
void RF_Power_SetWiperData(const uint8_t *wipers, const float *targets);

/**
  * @brief  Read back stored wiper data
  * @param  wipers:  output uint8_t[RF_PA_COUNT]
  * @param  targets: output float[RF_PA_COUNT]
  */
void RF_Power_GetWiperData(uint8_t *wipers, float *targets);

/**
  * @brief  Check if wiper data has been stored in flash
  * @retval 1 if valid, 0 if not stored (using config.h defaults)
  */
uint8_t RF_Power_IsWipersValid(void);

/**
  * @brief  Save basic hardware params (Vref, resistor dividers) to RAM.
  *         Call RF_Power_SaveCalibration() to persist to flash.
  */
void RF_Power_SetBasicParams(const RF_BasicParams_t *p);

/**
  * @brief  Read back stored basic params
  * @param  p: output buffer (zeroed if not yet stored)
  */
void RF_Power_GetBasicParams(RF_BasicParams_t *p);

/**
  * @brief  Check if basic params have been stored in flash
  * @retval 1 if valid, 0 if not stored
  */
uint8_t RF_Power_IsBasicParamsValid(void);

/**
  * @brief  Save all calibration data to EEPROM (lookup + sparse + basic params)
  * @retval 0 on success, -1 on error
  */
int RF_Power_SaveCalibration(void);

/**
  * @brief  Reset calibration to factory defaults
  * @retval 0 on success, -1 on error
  */
int RF_Power_ResetCalibration(void);

/**
  * @brief  Check if RF power calibration is loaded
  * @retval 1 if calibrated, 0 if using defaults
  */
uint8_t RF_Power_IsCalibrated(void);

#ifdef __cplusplus
}
#endif

#endif /* RF_POWER_H */
