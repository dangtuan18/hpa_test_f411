/**
 ******************************************************************************
 * @file    app_task.c
 * @brief   Main application task
 *
 * Power-on sequence:
 *   INIT → CHECK_VNEG → ENABLE_VD → MONITOR / FAULT
 *
 * VD enable condition (all must be in range simultaneously):
 *   HMC996         : -5.0V ≤ Vneg ≤ -0.5V
 *   CMPA601C025F   : -5.0V ≤ Vneg ≤ -2.0V
 *   CGHV96100F2    : -5.0V ≤ Vneg ≤ -2.0V
 *   CGHV96130F x4  : -5.0V ≤ Vneg ≤ -2.0V
 *
 * ISR rule: HAL_UART_RxCpltCallback feeds parser + accumulates ASCII only.
 *           No I2C / SPI calls in ISR context.
 *
 * F411 Nucleo adaptations (hardware not present — logic test only):
 *   - USART1 (PA9/PA10) used for KDCS protocol (ST-Link VCP is USART2)
 *   - SPI handles passed as NULL (AD5260 write is fake/no-op)
 *   - SPI4_NSS remapped to GPIOC/PC10; SPI5_NSS remapped to GPIOC/PC11
 ******************************************************************************
 */

#include "app_task.h"
#include "internal_adc.h"
#include "ad5260.h"
#include "ad7992.h"
#include "nct75.h"
#include "kdcs_protocol.h"
#include "rf_power.h"
#include "config.h"
#include "debug_log.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================
 * External handles (defined by CubeMX in main.c)
 * ========================================================= */
//extern SPI_HandleTypeDef hspi1;
//extern SPI_HandleTypeDef hspi2;
//extern SPI_HandleTypeDef hspi4;
//extern SPI_HandleTypeDef hspi5;
extern UART_HandleTypeDef huart1;

/* =========================================================
 * AD5260 CS pin map (PA index → CS port/pin)
 * F411 Nucleo: SPI4/SPI5 not available on LQFP64 — CS GPIOs remapped
 * ========================================================= */
#define SPI1_NSS_Port   GPIOA
#define SPI1_NSS_Pin    GPIO_PIN_4   /* PA_CGHV96100F2  */
#define SPI2_NSS_Port   GPIOB
#define SPI2_NSS_Pin    GPIO_PIN_12  /* PA_CMPA601C025F */
#define SPI4_NSS_Port   GPIOC
#define SPI4_NSS_Pin    GPIO_PIN_10  /* PA_HMC996       (remapped from PE11) */
#define SPI5_NSS_Port   GPIOC
#define SPI5_NSS_Pin    GPIO_PIN_11  /* PA_CGHV96130F_4 (remapped from PF6)  */
/* PA_CGHV96130F_1/2/3 → AD5260_CS_4/5/6 from main.h */

/* =========================================================
 * State machine
 * ========================================================= */
typedef enum {
    STATE_INIT = 0,
    STATE_CHECK_VNEG,
    STATE_ENABLE_VD,
    STATE_MONITOR,
    STATE_FAULT
} AppState_t;

static AppState_t s_state = STATE_INIT;

/* =========================================================
 * Runtime flags
 * ========================================================= */
static uint8_t  s_auto_tune    = 0;
static uint8_t  s_vd_enabled   = 0;
static uint32_t s_log_interval = 500;

/* =========================================================
 * Wiper shadow & voltage targets (indexed by PA_xxx)
 * ========================================================= */
static uint8_t s_wipers[PA_COUNT] = {
    AD5260_1_INIT_WIPER,   /* PA_HMC996       */
    AD5260_2_INIT_WIPER,   /* PA_CMPA601C025F */
    AD5260_3_INIT_WIPER,   /* PA_CGHV96100F2  */
    AD5260_4_INIT_WIPER,   /* PA_CGHV96130F_1 */
    AD5260_5_INIT_WIPER,   /* PA_CGHV96130F_2 */
    AD5260_6_INIT_WIPER,   /* PA_CGHV96130F_3 */
    AD5260_7_INIT_WIPER,   /* PA_CGHV96130F_4 */
};

static float s_targets[PA_COUNT] = {
    HMC996_VNEG_TARGET,
    CMPA601C025F_VNEG_TARGET,
    CGHV96100F2_VNEG_TARGET,
    CGHV96130F_VNEG_TARGET,
    CGHV96130F_2_VNEG_TARGET,
    CGHV96130F_3_VNEG_TARGET,
    CGHV96130F_4_VNEG_TARGET,
};

/* =========================================================
 * Per-PA lookup tables
 * ========================================================= */
static const float VNEG_SCALE[PA_COUNT] = {
    HMC996_VNEG_SCALE,       CMPA601C025F_VNEG_SCALE, CGHV96100F2_VNEG_SCALE,
    CGHV96130F_VNEG_SCALE,   CGHV96130F_2_VNEG_SCALE,
    CGHV96130F_3_VNEG_SCALE, CGHV96130F_4_VNEG_SCALE
};
static const float VNEG_OFFSET[PA_COUNT] = {
    HMC996_VNEG_OFFSET,       CMPA601C025F_VNEG_OFFSET, CGHV96100F2_VNEG_OFFSET,
    CGHV96130F_VNEG_OFFSET,   CGHV96130F_2_VNEG_OFFSET,
    CGHV96130F_3_VNEG_OFFSET, CGHV96130F_4_VNEG_OFFSET
};

static const float VNEG_MIN[PA_COUNT] = {
    HMC996_VNEG_MIN,       CMPA601C025F_VNEG_MIN, CGHV96100F2_VNEG_MIN,
    CGHV96130F_VNEG_MIN,   CGHV96130F_2_VNEG_MIN,
    CGHV96130F_3_VNEG_MIN, CGHV96130F_4_VNEG_MIN,
};
static const float VNEG_MAX[PA_COUNT] = {
    HMC996_VNEG_MAX,       CMPA601C025F_VNEG_MAX, CGHV96100F2_VNEG_MAX,
    CGHV96130F_VNEG_MAX,   CGHV96130F_2_VNEG_MAX,
    CGHV96130F_3_VNEG_MAX, CGHV96130F_4_VNEG_MAX,
};

/* =========================================================
 * Runtime positive-rail scale factors
 * Initialized from config.h defaults; overridden at App_Init()
 * if BasicParams have been stored in flash.
 * V_actual = adc_raw * s_scale_xxx
 * ========================================================= */
static float s_scale_40vft = VD_40V_FT_SCALE;
static float s_scale_5v    = VD_5V_SCALE;
static float s_scale_40vin = VD_40VIN_SCALE;
static float s_scale_28v   = VD_28V_SCALE;

/* ADC3 DMA buffer index per PA (must match CubeMX scan order in adc_driver.h) */
static const uint8_t VNEG_ADC_IDX[PA_COUNT] = {
    IDX_HMC996_VNEG,      IDX_CMPA601C025F_VNEG, IDX_CGHV96100F2_VNEG,
    IDX_CGHV96130F_VNEG,  IDX_CGHV96130F_2_VNEG,
    IDX_CGHV96130F_3_VNEG,IDX_CGHV96130F_4_VNEG
};

/* D-value → Vgate: V_gate = V_B − Swing × D / 256 */
static const float VB[PA_COUNT] = {
    HMC996_VNEG_VB,      CMPA601C025F_VNEG_VB, CGHV96100F2_VNEG_VB,
    CGHV96130F_VNEG_VB,  CGHV96130F_VNEG_VB,
    CGHV96130F_VNEG_VB,  CGHV96130F_VNEG_VB
};
static const float SWING[PA_COUNT] = {
    HMC996_VNEG_SWING,      CMPA601C025F_VNEG_SWING, CGHV96100F2_VNEG_SWING,
    CGHV96130F_VNEG_SWING,  CGHV96130F_VNEG_SWING,
    CGHV96130F_VNEG_SWING,  CGHV96130F_VNEG_SWING
};

static const char *PA_NAME[PA_COUNT] = {
    "HMC996", "CMPA601", "CGHV100",
    "CGHV130_1", "CGHV130_2", "CGHV130_3", "CGHV130_4"
};

/* =========================================================
 * KDCS protocol state
 * ========================================================= */
static KDCS_Parser_t    s_parser;
static KDCS_Frame_t     s_frame;
static volatile uint8_t s_frame_pending = 0;

static KDCS_SetVneg_t   s_pending_vneg;
static uint8_t          s_pending_seq;
static uint8_t          s_pending_valid = 0;

/* =========================================================
 * ASCII command buffer (USART1)
 * ========================================================= */
#define CMD_BUF_SIZE 64
static uint8_t          s_rx_byte;
static char             s_cmd_buf[CMD_BUF_SIZE];
static uint8_t          s_cmd_idx = 0;
static char             s_ascii_cmd[CMD_BUF_SIZE];
static volatile uint8_t s_ascii_pending = 0;

/* =========================================================
 * Private — hardware control
 * ========================================================= */

static void set_vd_enable(uint8_t en)
{
    if (en) {
        HAL_GPIO_WritePin(VD_EN_1_GPIO_Port, VD_EN_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(VD_EN_2_GPIO_Port, VD_EN_2_Pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(VD_EN_1_GPIO_Port, VD_EN_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(VD_EN_2_GPIO_Port, VD_EN_2_Pin, GPIO_PIN_RESET);
    }
    s_vd_enabled = en;
}

static void write_wiper(uint8_t pa_idx, uint8_t val)
{
    s_wipers[pa_idx] = val;
    switch (pa_idx) {
        case PA_HMC996:       AD5260_Write(NULL, SPI4_NSS_Port,         SPI4_NSS_Pin,        val); break;
        case PA_CMPA601C025F: AD5260_Write(NULL, SPI2_NSS_Port,         SPI2_NSS_Pin,        val); break;
        case PA_CGHV96100F2:  AD5260_Write(NULL, SPI1_NSS_Port,         SPI1_NSS_Pin,        val); break;
        case PA_CGHV96130F_1: AD5260_Write(NULL, AD5260_CS_4_GPIO_Port, AD5260_CS_4_Pin,     val); break;
        case PA_CGHV96130F_2: AD5260_Write(NULL, AD5260_CS_5_GPIO_Port, AD5260_CS_5_Pin,     val); break;
        case PA_CGHV96130F_3: AD5260_Write(NULL, AD5260_CS_6_GPIO_Port, AD5260_CS_6_Pin,     val); break;
        case PA_CGHV96130F_4: AD5260_Write(NULL, SPI5_NSS_Port,         SPI5_NSS_Pin,        val); break;
        default: break;
    }
}

static void init_all_wipers(void)
{
    for (uint8_t i = 0; i < PA_COUNT; i++)
        write_wiper(i, s_wipers[i]);
}

/* =========================================================
 * Private — ADC reads
 * uint16_t read from DMA buffer is atomic on ARM Cortex-M4
 * ========================================================= */

static float read_vneg(uint8_t pa_idx)
{
    return g_adc3_buffer[VNEG_ADC_IDX[pa_idx]] * VNEG_SCALE[pa_idx]
           + VNEG_OFFSET[pa_idx];
}

static uint8_t check_vneg_all(void)
{
    for (uint8_t i = 0; i < PA_COUNT; i++) {
        float v = read_vneg(i);
        if (v < VNEG_MIN[i] || v > VNEG_MAX[i]) return 0;
    }
    return 1;
}

/* Compute runtime scale factors from stored BasicParams.
 * V_actual = adc_raw * (vref/4095) * (r_upper+r_lower)/r_lower */
static void apply_basic_params(const RF_BasicParams_t *p)
{
    float vref   = p->vref_mv / 1000.0f;
    float adc_fs = 4095.0f;
    if (p->r40vft_lower > 0)
        s_scale_40vft = (float)(p->r40vft_upper + p->r40vft_lower) / p->r40vft_lower * vref / adc_fs;
    if (p->r5v_lower > 0)
        s_scale_5v    = (float)(p->r5v_upper    + p->r5v_lower)    / p->r5v_lower    * vref / adc_fs;
    if (p->r40vin_lower > 0)
        s_scale_40vin = (float)(p->r40vin_upper + p->r40vin_lower) / p->r40vin_lower * vref / adc_fs;
    if (p->r28v_lower > 0)
        s_scale_28v   = (float)(p->r28v_upper   + p->r28v_lower)   / p->r28v_lower   * vref / adc_fs;
}

static uint8_t check_pos_rails(void)
{
    float v;
    v = g_adc2_buffer[IDX_40V_FT] * s_scale_40vft;
    if (v < VD_40V_FT_MIN || v > VD_40V_FT_MAX) return 0;

    v = g_adc2_buffer[IDX_5V] * s_scale_5v;
    if (v < VD_5V_MIN || v > VD_5V_MAX) return 0;

    v = g_adc2_buffer[IDX_40VIN] * s_scale_40vin;
    if (v < VD_40VIN_MIN || v > VD_40VIN_MAX) return 0;

    v = g_adc2_buffer[IDX_28V] * s_scale_28v;
    if (v < VD_28V_MIN || v > VD_28V_MAX) return 0;

    return 1;
}

/* =========================================================
 * Private — closed-loop wiper tuning (every 50ms)
 * ========================================================= */
static void run_auto_tune(void)
{
    for (uint8_t i = 0; i < PA_COUNT; i++) {
        float v = read_vneg(i);
        if (fabsf(v - s_targets[i]) <= 0.1f) continue;

        uint8_t w = s_wipers[i];
        if (v > s_targets[i]) {
            if (w < 255) write_wiper(i, w + 1);
        } else {
            if (w > 0) write_wiper(i, w - 1);
        }
    }
}

/* =========================================================
 * Private — KDCS telemetry (every 100ms)
 * Sends dBm-converted RF power values, not raw ADC
 * ========================================================= */
static void send_telemetry(void)
{
    static uint8_t seq = 0;
    uint8_t buf[KDCS_MAX_FRAME];
    KDCS_Telemetry_t t = {0};

    float temp = 0.0f;
    nct75_read(&temp);
    t.temp_x10 = (int16_t)(temp * 10.0f);

    uint16_t rf = 0;
    rfin_read(&rf);
    t.hf_in_dbm_x10  = (int16_t)(RF_Power_GetRfInDbm(rf)  * 10.0f);
    rfout_read(&rf);
    t.hf_out_dbm_x10 = (int16_t)(RF_Power_GetRfOutDbm(rf) * 10.0f);

    for (uint8_t i = 0; i < PA_COUNT; i++)
        t.vneg_actual_x10[i] = (int16_t)(read_vneg(i) * 10.0f);

    t.v5_mv     = (uint16_t)(g_adc2_buffer[IDX_5V]     * s_scale_5v    * 1000.0f);
    t.v28_x10   = (uint16_t)(g_adc2_buffer[IDX_28V]    * s_scale_28v   * 10.0f);
    t.v40ft_x10 = (uint16_t)(g_adc2_buffer[IDX_40V_FT] * s_scale_40vft * 10.0f);
    t.v40in_x10 = (uint16_t)(g_adc2_buffer[IDX_40VIN]  * s_scale_40vin * 10.0f);

    uint16_t len = KDCS_Build_Telemetry(buf, seq++, 0x01, 0x01, &t);
    HAL_UART_Transmit(&huart1, buf, len, 50);
}

/* =========================================================
 * Private — KDCS binary frame handler (main-loop context)
 * ========================================================= */
static void handle_kdcs_frame(const KDCS_Frame_t *f)
{
    uint8_t  tx[KDCS_MAX_FRAME];
    uint16_t tx_len;
    KDCS_Ack_t ack;

    switch (f->msg_id) {

        case MSG_READ_STATUS_REQ: {
            KDCS_StatusResponse_t st = {
                .basic_params_valid = RF_Power_IsBasicParamsValid(),
                .calib_valid        = RF_Power_IsCalibrated(),
                .wipers_valid       = RF_Power_IsWipersValid(),
            };
            tx_len = KDCS_Build_StatusResponse(tx, f->seq, f->sys_id, f->comp_id, &st);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_SET_BASIC_PARAMS: {
            uint8_t status = KDCS_STATUS_FAIL;
            if (f->length == sizeof(KDCS_BasicParams_t)) {
                RF_BasicParams_t rf_p;
                memcpy(&rf_p, KDCS_GetBasicParams(f), sizeof(RF_BasicParams_t));
                RF_Power_SetBasicParams(&rf_p);
                apply_basic_params(&rf_p);
                status = (RF_Power_SaveCalibration() == 0) ? KDCS_STATUS_OK
                                                           : KDCS_STATUS_FAIL;
                if (status == KDCS_STATUS_OK)
                    Debug_Log("BasicParams saved & applied");
                else
                    Debug_Log("BasicParams save FAILED");
            } else {
                Debug_Log("BasicParams rejected: bad len %u (expect %u)",
                          f->length, (unsigned)sizeof(KDCS_BasicParams_t));
            }
            ack = (KDCS_Ack_t){ MSG_SET_BASIC_PARAMS, f->seq, status };
            tx_len = KDCS_Build_Ack(tx, f->seq, f->sys_id, f->comp_id, &ack);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_READ_BASIC_PARAMS_REQ: {
            RF_BasicParams_t rf_p;
            RF_Power_GetBasicParams(&rf_p);
            KDCS_BasicParams_t kdcs_p;
            memcpy(&kdcs_p, &rf_p, sizeof(KDCS_BasicParams_t));
            tx_len = KDCS_Build_BasicParamsResponse(tx, f->seq, f->sys_id, f->comp_id,
                                                    &kdcs_p);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_READ_WIPERS_REQ: {
            KDCS_WipersResponse_t resp;
            memcpy(resp.wipers, s_wipers, PA_COUNT);
            resp._pad = 0;
            for (uint8_t i = 0; i < PA_COUNT; i++)
                resp.targets[i] = s_targets[i];
            tx_len = KDCS_Build_WipersResponse(tx, f->seq, f->sys_id, f->comp_id, &resp);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_SAVE_WIPERS: {
            RF_Power_SetWiperData(s_wipers, s_targets);
            uint8_t wiper_status = (RF_Power_SaveCalibration() == 0) ? KDCS_STATUS_OK
                                                                      : KDCS_STATUS_FAIL;
            if (wiper_status == KDCS_STATUS_OK)
                Debug_Log("Wipers saved: %u %u %u %u %u %u %u",
                          s_wipers[0], s_wipers[1], s_wipers[2], s_wipers[3],
                          s_wipers[4], s_wipers[5], s_wipers[6]);
            else
                Debug_Log("Wipers save FAILED");
            ack = (KDCS_Ack_t){ MSG_SAVE_WIPERS, f->seq, wiper_status };
            tx_len = KDCS_Build_Ack(tx, f->seq, f->sys_id, f->comp_id, &ack);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_READ_ADC_REQ: {
            KDCS_AdcResponse_t resp = {0};
            uint16_t ch = 0;
            rfin_read(&ch);  resp.hf_in_adc  = ch;
            rfout_read(&ch); resp.hf_out_adc = ch;
            tx_len = KDCS_Build_AdcResponse(tx, f->seq, f->sys_id, f->comp_id, &resp);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_SET_CALIB_ALL: {
            uint8_t status = KDCS_STATUS_FAIL;
            if (f->length == sizeof(KDCS_CalibAll_t)) {
                RF_CalibAll_t rf_cal;
                memcpy(&rf_cal, KDCS_GetCalibAll(f), sizeof(RF_CalibAll_t));
                RF_Power_SetCalibAll(&rf_cal);
                status = (RF_Power_SaveCalibration() == 0) ? KDCS_STATUS_OK
                                                           : KDCS_STATUS_FAIL;
                if (status == KDCS_STATUS_OK)
                    Debug_Log("CALIB saved: %d pin pts, %d pout pts",
                              RF_PIN_POINTS, RF_POUT_POINTS);
                else
                    Debug_Log("CALIB save FAILED (flash write error)");
            } else {
                Debug_Log("CALIB rejected: bad payload len %u (expect %u)",
                          f->length, (unsigned)sizeof(KDCS_CalibAll_t));
            }
            ack = (KDCS_Ack_t){ MSG_SET_CALIB_ALL, f->seq, status };
            tx_len = KDCS_Build_Ack(tx, f->seq, f->sys_id, f->comp_id, &ack);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_READ_CALIB_REQ: {
            RF_CalibAll_t rf_cal;
            RF_Power_GetCalibAll(&rf_cal);
            KDCS_CalibAll_t kdcs_cal;
            memcpy(&kdcs_cal, &rf_cal, sizeof(KDCS_CalibAll_t));
            tx_len = KDCS_Build_CalibResponse(tx, f->seq, f->sys_id, f->comp_id,
                                              &kdcs_cal);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_SET_VNEG: {
            const KDCS_SetVneg_t *p = KDCS_GetSetVneg(f);
            if (!KDCS_Vneg_IsValid(p)) {
                ack = (KDCS_Ack_t){ MSG_SET_VNEG, f->seq, KDCS_STATUS_REJECTED };
                tx_len = KDCS_Build_Ack(tx, f->seq, f->sys_id, f->comp_id, &ack);
                HAL_UART_Transmit(&huart1, tx, tx_len, 50);
                break;
            }
            s_pending_vneg  = *p;
            s_pending_seq   = f->seq;
            s_pending_valid = 1;
            KDCS_VnegEcho_t echo = *p;
            tx_len = KDCS_Build_VnegEcho(tx, f->seq, f->sys_id, f->comp_id, &echo);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        case MSG_VNEG_CONFIRM: {
            const KDCS_VnegConfirm_t *p = KDCS_GetVnegConfirm(f);
            ack.ack_msg_id = MSG_VNEG_CONFIRM;
            ack.ack_seq    = f->seq;
            if (p->confirm_token != KDCS_CONFIRM_TOKEN ||
                !s_pending_valid ||
                p->confirm_seq != s_pending_seq) {
                ack.status = KDCS_STATUS_FAIL;
            } else {
                App_Apply_VnegTargets(&s_pending_vneg);
                s_pending_valid = 0;
                ack.status = KDCS_STATUS_OK;
            }
            tx_len = KDCS_Build_Ack(tx, f->seq, f->sys_id, f->comp_id, &ack);
            HAL_UART_Transmit(&huart1, tx, tx_len, 50);
            break;
        }

        default: break;
    }
}

/* =========================================================
 * Private — ASCII debug commands
 * ========================================================= */
static void print_status(void)
{
    Debug_Log("--- STATUS ---");

    float temp = 0.0f;
    nct75_read(&temp);
    Debug_Log("TEMP: %.2f C", temp);

    uint16_t rf = 0;
    rfin_read(&rf);
    Debug_Log("RF_IN  ADC: %u  %.1f dBm", rf, (double)RF_Power_GetRfInDbm(rf));
    rfout_read(&rf);
    Debug_Log("RF_OUT ADC: %u  %.1f dBm", rf, (double)RF_Power_GetRfOutDbm(rf));

    for (uint8_t i = 0; i < PA_COUNT; i++) {
        float v = read_vneg(i);
        Debug_Log("VNEG %s: %.2f V  target %.2f  range [%.1f ~ %.1f]",
            PA_NAME[i], (double)v, (double)s_targets[i],
            (double)VNEG_MIN[i], (double)VNEG_MAX[i]);
    }

    Debug_Log("VPOS: 5V=%.2f  28V=%.2f  40VFT=%.2f  40VIN=%.2f",
        (double)(g_adc2_buffer[IDX_5V]     * s_scale_5v),
        (double)(g_adc2_buffer[IDX_28V]    * s_scale_28v),
        (double)(g_adc2_buffer[IDX_40V_FT] * s_scale_40vft),
        (double)(g_adc2_buffer[IDX_40VIN]  * s_scale_40vin));

    Debug_Log("WIPER: %u %u %u %u %u %u %u",
        s_wipers[0], s_wipers[1], s_wipers[2], s_wipers[3],
        s_wipers[4], s_wipers[5], s_wipers[6]);

    static const char *STATE_STR[] = {
        "INIT","CHECK_VNEG","ENABLE_VD","MONITOR","FAULT"
    };
    Debug_Log("STATE: %s  AUTO: %s  VD: %s  LOG: %lums",
        STATE_STR[s_state],
        s_auto_tune  ? "ON" : "OFF",
        s_vd_enabled ? "ON" : "OFF",
        s_log_interval);

    Debug_Log("--------------");
}

static void handle_ascii_cmd(const char *cmd)
{
    if (strcmp(cmd, "STATUS") == 0) {
        print_status();

    } else if (strcmp(cmd, "VD ON") == 0) {
        set_vd_enable(1);
        Debug_Log("OK: VD ON");

    } else if (strcmp(cmd, "VD OFF") == 0) {
        set_vd_enable(0);
        Debug_Log("OK: VD OFF");

    } else if (strcmp(cmd, "AUTO ON") == 0) {
        s_auto_tune = 1;
        Debug_Log("OK: Auto-tune ON");

    } else if (strcmp(cmd, "AUTO OFF") == 0) {
        s_auto_tune = 0;
        Debug_Log("OK: Auto-tune OFF");

    } else if (strncmp(cmd, "LOG ", 4) == 0) {
        int ms = atoi(cmd + 4);
        if (ms >= 100 && ms <= 10000) {
            s_log_interval = (uint32_t)ms;
            Debug_Log("OK: LOG %d ms", ms);
        } else {
            Debug_Log("ERR: LOG <100-10000>");
        }

    } else if (strncmp(cmd, "VNEG ", 5) == 0) {
        float val = (float)atof(cmd + 5);
        val = fmaxf(-10.0f, fminf(0.0f, val));
        for (uint8_t i = 0; i < PA_COUNT; i++) s_targets[i] = val;
        Debug_Log("OK: ALL VNEG target = %.2f V", (double)val);

    } else if (strncmp(cmd, "WIPER ", 6) == 0) {
        int idx, val;
        if (sscanf(cmd + 6, "%d %d", &idx, &val) == 2 &&
            idx >= 1 && idx <= 7 && val >= 0 && val <= 255) {
            write_wiper((uint8_t)(idx - 1), (uint8_t)val);
            Debug_Log("OK: WIPER %d = %d", idx, val);
        } else {
            Debug_Log("ERR: WIPER <1-7> <0-255>");
        }

    } else if (strcmp(cmd, "HELP") == 0) {
        Debug_Log("Commands:");
        Debug_Log("  STATUS | VD ON/OFF | AUTO ON/OFF");
        Debug_Log("  LOG <ms> | VNEG <val> | WIPER <1-7> <0-255>");

    } else if (strlen(cmd) > 0) {
        Debug_Log("Unknown: '%s'  (try HELP)", cmd);
    }
}

/* =========================================================
 * UART RX callback — ISR context
 * ONLY feeds parser and accumulates ASCII chars.
 * On CR/LF: snapshot to s_ascii_cmd and set s_ascii_pending flag.
 * handle_ascii_cmd() is called from App_Task() (main-loop context).
 * No I2C / SPI / blocking calls here.
 * ========================================================= */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    uint8_t b = s_rx_byte;

    /* KDCS binary parser */
    if (KDCS_Parser_Feed(&s_parser, b, &s_frame) && s_frame.crc_ok)
        s_frame_pending = 1;

    /* ASCII command accumulation */
    if (b >= 0x20 && b <= 0x7E) {
        if (s_cmd_idx < CMD_BUF_SIZE - 1)
            s_cmd_buf[s_cmd_idx++] = (char)b;
    } else if (b == '\r' || b == '\n') {
        if (s_cmd_idx > 0 && !s_ascii_pending) {
            s_cmd_buf[s_cmd_idx] = '\0';
            memcpy(s_ascii_cmd, s_cmd_buf, s_cmd_idx + 1);
            s_ascii_pending = 1;
        }
        s_cmd_idx = 0;
    }

    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}

/* =========================================================
 * Public API
 * ========================================================= */

void App_Apply_VnegTargets(const KDCS_SetVneg_t *p)
{
    for (uint8_t i = 0; i < PA_COUNT; i++) {
        if (p->apply_mask & (1u << i)) {
            write_wiper(i, p->d[i]);
            s_targets[i] = VB[i] - SWING[i] * p->d[i] / 256.0f;
        }
    }
    /* Do NOT enable auto-tune here — user sets exact D-values, auto-tune
     * would immediately drift s_wipers[] before MSG_SAVE_WIPERS arrives.
     * Enable auto-tune via ASCII "AUTO ON" when closed-loop control is needed. */
}

void App_Init(void)
{
    s_state         = STATE_INIT;
    s_auto_tune     = 0;
    s_vd_enabled    = 0;
    s_log_interval  = 500;
    s_frame_pending = 0;
    s_pending_valid = 0;
    s_cmd_idx       = 0;

    RF_Power_Init();
    if (RF_Power_IsBasicParamsValid()) {
        RF_BasicParams_t rf_p;
        RF_Power_GetBasicParams(&rf_p);
        apply_basic_params(&rf_p);
    }
    if (RF_Power_IsWipersValid()) {
        RF_Power_GetWiperData(s_wipers, s_targets);
    }
    KDCS_Parser_Init(&s_parser);
    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}

void App_Task(void)
{
    static uint32_t last_log  = 0;
    static uint32_t last_tune = 0;
    static uint32_t last_tele = 0;

    if (s_frame_pending) {
        s_frame_pending = 0;
        handle_kdcs_frame(&s_frame);
    }

    if (s_ascii_pending) {
        s_ascii_pending = 0;
        handle_ascii_cmd(s_ascii_cmd);
    }

    /* Periodic KDCS telemetry every 100ms */
    if (HAL_GetTick() - last_tele >= 100) {
        last_tele = HAL_GetTick();
        send_telemetry();
    }

    switch (s_state) {

        case STATE_INIT:
            init_all_wipers();
            set_vd_enable(0);
            HAL_GPIO_WritePin(EN_PULSE_GPIO_Port, EN_PULSE_Pin, GPIO_PIN_RESET);
            Debug_Log("=== HPA CONTROLLER ===");
            Debug_Log("Waiting for Vneg to settle...");
            s_state = STATE_CHECK_VNEG;
            break;

        case STATE_CHECK_VNEG:
            if (check_vneg_all()) {
                Debug_Log("Vneg OK — enabling positive supply");
                s_state = STATE_ENABLE_VD;
            }
            break;

        case STATE_ENABLE_VD:
            set_vd_enable(1);
            Debug_Log("VD enabled — entering MONITOR");
            s_state = STATE_MONITOR;
            break;

        case STATE_MONITOR:
            if (HAL_GetTick() - last_log >= s_log_interval) {
                last_log = HAL_GetTick();
                print_status();
            }

            if (s_auto_tune && HAL_GetTick() - last_tune >= 50) {
                last_tune = HAL_GetTick();
                run_auto_tune();
            }

            if (!check_vneg_all()) {
                Debug_Log("FAULT: negative voltage out of range — shutting down VD");
                s_state = STATE_FAULT;
            }
            break;

        case STATE_FAULT:
            if (s_vd_enabled) {
                set_vd_enable(0);
                HAL_GPIO_WritePin(EN_PULSE_GPIO_Port, EN_PULSE_Pin, GPIO_PIN_RESET);
                Debug_Log("FAULT: VD disabled, system halted");
            }
            break;
    }
}
