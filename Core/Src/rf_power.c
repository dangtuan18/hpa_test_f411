/**
  ******************************************************************************
  * @file    rf_power.c
  * @brief   RF Power measurement and dBm conversion
  *          Uses NimaLTD EEPROM emulation library for calibration storage
  ******************************************************************************
  */

#include "rf_power.h"
#include "eeprom_emulator.h"
#include <string.h>

#define RF_LOOKUP_SIZE  256

/*
 * Magic history:
 *   0x5A5A5A5A — original
 *   0x5A5A5A5B — sparse calibration table added
 *   0x5A5A5A5C — RF_BasicParams_t added
 *   0x5A5A5A5D — RF_WiperData_t added
 */
#define RF_CAL_MAGIC    0x5A5A5A5DU

/* Calibration data structure stored in EEPROM */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  calib_valid;                 /* 1 = RF calib sparse pts stored */
    uint8_t  basic_params_valid;          /* 1 = BasicParams stored         */
    uint8_t  wipers_valid;                /* 1 = WiperData stored           */
    uint8_t  _pad;
    RF_BasicParams_t basic_params;        /* 28 bytes                       */
    RF_WiperData_t   wiper_data;          /* 36 bytes                       */
    RF_CalibAll_t    calib;               /* 96 bytes sparse points         */
    float rf_in_lookup[RF_LOOKUP_SIZE];   /* 1024 bytes interpolation table */
    float rf_out_lookup[RF_LOOKUP_SIZE];  /* 1024 bytes interpolation table */
} RF_CalData_t;

/* RAM copy of calibration data */
static RF_CalData_t g_cal_data;
static uint8_t g_calibrated         = 0;
static uint8_t g_basic_params_valid = 0;
static uint8_t g_wipers_valid       = 0;

static void Load_Default_Tables(void)
{
    g_cal_data.magic              = RF_CAL_MAGIC;
    g_cal_data.calib_valid        = 0;
    g_cal_data.basic_params_valid = 0;
    g_cal_data.wipers_valid       = 0;
    memset(&g_cal_data.basic_params, 0, sizeof(RF_BasicParams_t));
    memset(&g_cal_data.wiper_data,   0, sizeof(RF_WiperData_t));
    memset(&g_cal_data.calib,        0, sizeof(RF_CalibAll_t));
    for (int i = 0; i < RF_LOOKUP_SIZE; i++) {
        float dbm = -40.0f + (70.0f * i / 255.0f);
        g_cal_data.rf_in_lookup[i]  = dbm;
        g_cal_data.rf_out_lookup[i] = dbm;
    }
}

/*
 * Fill a 256-entry lookup table from n_pts sparse (adc, dbm_x10) calibration
 * points via piecewise linear interpolation. Points must be sorted by adc.
 */
static void Expand_Sparse_To_Lookup(const RF_CalibPoint_t *pts, uint8_t n_pts,
                                     float *lookup)
{
    for (int i = 0; i < RF_LOOKUP_SIZE; i++) {
        uint32_t adc = (uint32_t)i * 4095 / (RF_LOOKUP_SIZE - 1);

        if (n_pts == 0) {
            lookup[i] = 0.0f;
            continue;
        }
        if (adc <= (uint32_t)pts[0].adc) {
            lookup[i] = pts[0].dbm_x10 / 10.0f;
            continue;
        }
        if (adc >= (uint32_t)pts[n_pts - 1].adc) {
            lookup[i] = pts[n_pts - 1].dbm_x10 / 10.0f;
            continue;
        }
        for (uint8_t j = 0; j < n_pts - 1; j++) {
            if (adc >= (uint32_t)pts[j].adc && adc <= (uint32_t)pts[j + 1].adc) {
                float t = (float)(adc - pts[j].adc)
                        / (float)(pts[j + 1].adc - pts[j].adc);
                lookup[i] = pts[j].dbm_x10 / 10.0f
                           + t * ((pts[j + 1].dbm_x10 - pts[j].dbm_x10) / 10.0f);
                break;
            }
        }
    }
}

static float Interpolate_Dbm(uint16_t adc_raw, const float *table)
{
    uint32_t index = ((uint32_t)adc_raw * 255) / 4095;

    if (index >= RF_LOOKUP_SIZE - 1) {
        return table[RF_LOOKUP_SIZE - 1];
    }

    uint32_t adc_per_step = 4095 / (RF_LOOKUP_SIZE - 1);
    uint32_t adc_low  = index * adc_per_step;
    uint32_t adc_high = (index + 1) * adc_per_step;
    float    y0       = table[index];
    float    y1       = table[index + 1];

    if (adc_high == adc_low) return y0;
    float fraction = (float)(adc_raw - adc_low) / (float)(adc_high - adc_low);
    return y0 + (y1 - y0) * fraction;
}

int RF_Power_Init(void)
{
    if (!EE_Init(&g_cal_data, sizeof(RF_CalData_t))) {
        Load_Default_Tables();
        g_calibrated         = 0;
        g_basic_params_valid = 0;
        return -1;
    }

    EE_Read();

    if (g_cal_data.magic != RF_CAL_MAGIC) {
        Load_Default_Tables();
        g_calibrated         = 0;
        g_basic_params_valid = 0;
        return -1;
    }

    g_calibrated         = g_cal_data.calib_valid;
    g_basic_params_valid = g_cal_data.basic_params_valid;
    g_wipers_valid       = g_cal_data.wipers_valid;
    return 0;
}

float RF_Power_GetRfInDbm(uint16_t adc_raw)
{
    return Interpolate_Dbm(adc_raw, g_cal_data.rf_in_lookup);
}

float RF_Power_GetRfOutDbm(uint16_t adc_raw)
{
    return Interpolate_Dbm(adc_raw, g_cal_data.rf_out_lookup);
}

void RF_Power_SetCalibAll(const RF_CalibAll_t *cal)
{
    g_cal_data.calib       = *cal;
    g_cal_data.calib_valid = 1;
    g_calibrated           = 1;
    Expand_Sparse_To_Lookup(cal->pin,  RF_PIN_POINTS,  g_cal_data.rf_in_lookup);
    Expand_Sparse_To_Lookup(cal->pout, RF_POUT_POINTS, g_cal_data.rf_out_lookup);
}

void RF_Power_GetCalibAll(RF_CalibAll_t *cal)
{
    *cal = g_cal_data.calib;
}

void RF_Power_SetWiperData(const uint8_t *wipers, const float *targets)
{
    for (int i = 0; i < RF_PA_COUNT; i++) {
        g_cal_data.wiper_data.wipers[i]  = wipers[i];
        g_cal_data.wiper_data.targets[i] = targets[i];
    }
    g_cal_data.wipers_valid = 1;
    g_wipers_valid          = 1;
}

void RF_Power_GetWiperData(uint8_t *wipers, float *targets)
{
    for (int i = 0; i < RF_PA_COUNT; i++) {
        wipers[i]  = g_cal_data.wiper_data.wipers[i];
        targets[i] = g_cal_data.wiper_data.targets[i];
    }
}

uint8_t RF_Power_IsWipersValid(void)
{
    return g_wipers_valid;
}

void RF_Power_SetBasicParams(const RF_BasicParams_t *p)
{
    g_cal_data.basic_params       = *p;
    g_cal_data.basic_params_valid = 1;
    g_basic_params_valid           = 1;
}

void RF_Power_GetBasicParams(RF_BasicParams_t *p)
{
    *p = g_cal_data.basic_params;
}

uint8_t RF_Power_IsBasicParamsValid(void)
{
    return g_basic_params_valid;
}

int RF_Power_SaveCalibration(void)
{
    g_cal_data.magic = RF_CAL_MAGIC;
    if (!EE_Write()) return -1;
    return 0;
}

int RF_Power_ResetCalibration(void)
{
    Load_Default_Tables();
    if (!EE_Write()) return -1;
    g_calibrated         = 0;
    g_basic_params_valid = 0;
    g_wipers_valid       = 0;
    return 0;
}

uint8_t RF_Power_IsCalibrated(void)
{
    return g_calibrated;
}
