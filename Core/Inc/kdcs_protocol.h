/*
 * kdcs_protocol.h
 *
 *  Created on: May 11, 2026
 *      Author: vtx
 */

#ifndef INC_KDCS_PROTOCOL_H_
#define INC_KDCS_PROTOCOL_H_

/**
 * @file    kdcs_protocol.h
 * @brief   KDCS Power Amplifier Module — PC<->MCU communication protocol
 *
 * Frame structure:
 *   [STX=0xFE][LEN][SEQ][SYS_ID][COMP_ID][MSG_ID][DATA...][CRC_L][CRC_H]
 *
 *   STX    : 0xFE — start of frame marker
 *   LEN    : number of payload bytes
 *   SEQ    : sequence counter, wraps 0..255
 *   SYS_ID : reserved (set to 0x01 for KDCS module)
 *   COMP_ID: reserved (set to 0x01)
 *   MSG_ID : identifies message type (see MSG_* defines)
 *   CRC    : CRC-16 over bytes[LEN..last DATA byte], init=0xFFFF, STX excluded
 *            LSB transmitted first, then MSB
 *
 * Negative voltage 2-step flow (protects PA hardware):
 *   PC  ──MSG_SET_VNEG──────▶ MCU   (request)
 *   PC  ◀──MSG_VNEG_ECHO───── MCU   (MCU echoes values back, does NOT apply yet)
 *   PC  ──MSG_VNEG_CONFIRM──▶ MCU   (PC confirms, MCU applies)
 *   PC  ◀──MSG_ACK──────────── MCU  (done)
 */
#include <stdint.h>
#include <stdbool.h>

/* =========================================================
 * Frame constants
 * ========================================================= */
#define KDCS_STX            0xFE
#define KDCS_CRC_INIT       0xFFFF
#define KDCS_HEADER_LEN     6           /* STX+LEN+SEQ+SYSID+COMPID+MSGID */
#define KDCS_CRC_LEN        2
#define KDCS_MAX_PAYLOAD    128         /* must cover largest msg: CALIB_ALL=96  */
#define KDCS_MAX_FRAME      (KDCS_HEADER_LEN + KDCS_MAX_PAYLOAD + KDCS_CRC_LEN) /* 136 bytes */

#define KDCS_CONFIRM_TOKEN  0xA5        /* magic byte required in VNEG_CONFIRM */

/* =========================================================
 * Message IDs
 * ========================================================= */

/* PC → MCU */
#define MSG_READ_STATUS_REQ       0x00  /* Query what is stored in flash, no payload */
#define MSG_SET_BASIC_PARAMS      0x01  /* Set + save basic hardware params    */
#define MSG_READ_ADC_REQ          0x02  /* Request HF_In / HF_Out ADC values   */
#define MSG_SET_CALIB_ALL         0x03  /* Pin (9 pts) + Pout (15 pts) combined, 96 bytes */
#define MSG_READ_CALIB_REQ        0x04  /* Request read-back of stored calib   */
#define MSG_SET_VNEG              0x05  /* Request set negative voltage (7 PAs)*/
#define MSG_VNEG_CONFIRM          0x06  /* Confirm vneg after echo check       */
#define MSG_READ_BASIC_PARAMS_REQ 0x07  /* Request read-back of basic params   */
#define MSG_SAVE_WIPERS           0x08  /* Save current wipers+targets to flash*/
#define MSG_READ_WIPERS_REQ       0x09  /* Request read-back of wiper data     */

/* MCU → PC */
#define MSG_STATUS_RESPONSE       0x0F  /* Reply to MSG_READ_STATUS_REQ, 3 B   */
#define MSG_TELEMETRY             0x10  /* Periodic monitoring data (~100 ms)  */
#define MSG_ADC_RESPONSE          0x11  /* HF_In/HF_Out ADC reply              */
#define MSG_ACK                   0x12  /* Acknowledge a PC command            */
#define MSG_VNEG_ECHO             0x13  /* Echo vneg before applying           */
#define MSG_CALIB_RESPONSE        0x14  /* Reply to MSG_READ_CALIB_REQ, 96 B   */
#define MSG_BASIC_PARAMS_RESPONSE 0x15  /* Reply to MSG_READ_BASIC_PARAMS_REQ  */
#define MSG_WIPERS_RESPONSE       0x16  /* Reply to MSG_READ_WIPERS_REQ, 36 B  */

/* =========================================================
 * ACK status codes
 * ========================================================= */
#define KDCS_STATUS_OK          0x01
#define KDCS_STATUS_FAIL        0x00
#define KDCS_STATUS_REJECTED    0x02    /* Value out of safe range, refused    */
#define KDCS_STATUS_CRC_ERR     0x03    /* Frame received but CRC mismatch     */

/* =========================================================
 * PA indices — 7 Power Amplifiers
 * ========================================================= */
#define PA_HMC996               0
#define PA_CMPA601C025F         1
#define PA_CGHV96100F2          2
#define PA_CGHV96130F_1         3
#define PA_CGHV96130F_2         4
#define PA_CGHV96130F_3         5
#define PA_CGHV96130F_4         6
#define PA_COUNT                7

/* =========================================================
 * Payload structures — PC → MCU
 * ========================================================= */

/**
 * MSG_SET_BASIC_PARAMS (0x01)
 * Nạp hệ số cơ bản lần 1
 * Payload = 28 bytes = 14 × uint16 little-endian
 */
typedef struct __attribute__((packed)) {
    uint16_t vref_mv;        /* Vref in mV             e.g. 3300 = 3.300 V   */
    uint16_t r40vin_upper;   /* R_upper of 40V_IN divider (Ω)                 */
    uint16_t r40vin_lower;   /* R_lower of 40V_IN divider (Ω)                 */
    uint16_t scale_40vin;    /* Integer scale factor for 40V_IN               */
    uint16_t r40vft_upper;   /* R_upper of 40V_FT divider (Ω)                 */
    uint16_t r40vft_lower;   /* R_lower of 40V_FT divider (Ω)                 */
    uint16_t scale_40vft;    /* Integer scale factor for 40V_FT               */
    uint16_t r28v_upper;     /* R_upper of 28V divider (Ω)                    */
    uint16_t r28v_lower;     /* R_lower of 28V divider (Ω)                    */
    uint16_t scale_28v;      /* Integer scale factor for 28V                  */
    uint16_t r5v_upper;      /* R_upper of 5V divider (Ω)                     */
    uint16_t r5v_lower;      /* R_lower of 5V divider (Ω)                     */
    uint16_t scale_5v;       /* Integer scale factor for 5V                   */
    uint16_t temp_scale;     /* Temperature scale factor   e.g. 100           */
} KDCS_BasicParams_t;        /* 28 bytes                                      */

/**
 * One calibration point used by both PIN and POUT tables
 * dbm_x10 : power in 0.1 dBm steps  (e.g. -100 = -10.0 dBm, 540 = 54.0 dBm)
 * adc     : raw ADC value at that power level
 */
typedef struct __attribute__((packed)) {
    int16_t  dbm_x10;       /* Power level × 10                               */
    uint16_t adc;           /* Corresponding raw ADC reading                  */
} KDCS_CalibPoint_t;        /* 4 bytes                                        */

/**
 * MSG_SET_CALIB_ALL (0x03) — Input + Output power calibration combined
 * pin[9]  : -10.0 dBm to +6.0 dBm (step 2 dBm)
 * pout[15]: 54.0 dBm down to 47.0 dBm (step 0.5 dBm)
 * dbm_x10 unit: 0.1 dBm steps  e.g. -100 = -10.0 dBm, 540 = 54.0 dBm
 * Payload = 36 + 60 = 96 bytes
 */
typedef struct __attribute__((packed)) {
    KDCS_CalibPoint_t pin[9];           /* 36 bytes — input power table       */
    KDCS_CalibPoint_t pout[15];         /* 60 bytes — output power table      */
} KDCS_CalibAll_t;                      /* 96 bytes total                     */

/**
 * MSG_SET_VNEG (0x05)
 * Set AD5260 D-value (wiper position) for all 7 PA chips
 * Payload = 7 + 1 = 8 bytes
 * V_gate(D) = V_B − Swing × D / 256  (per-PA, see config.h)
 * D=0   → wiper B → V_gate = V_B  (least negative)
 * D=255 → wiper A → V_gate ≈ −5 V (most  negative, PA near cutoff)
 *
 * MCU must NOT apply immediately — echo back first, wait for CONFIRM
 */
typedef struct __attribute__((packed)) {
    uint8_t d[PA_COUNT];    /* AD5260 wiper D-value per PA, D ∈ [0, 255]      */
    uint8_t apply_mask;     /* Bit N = 1: apply to PA index N (0x7F = all 7)  */
} KDCS_SetVneg_t;           /* 8 bytes                                        */

/**
 * MSG_VNEG_CONFIRM (0x06)
 * PC confirms it received the correct VNEG_ECHO
 * Payload = 2 bytes
 */
typedef struct __attribute__((packed)) {
    uint8_t confirm_seq;    /* SEQ of the SET_VNEG command being confirmed     */
    uint8_t confirm_token;  /* Must equal KDCS_CONFIRM_TOKEN (0xA5)            */
} KDCS_VnegConfirm_t;

/* =========================================================
 * Payload structures — MCU → PC
 * ========================================================= */

/**
 * MSG_TELEMETRY (0x10)
 * Periodic monitoring data, MCU sends every ~500 ms
 * Payload = 28 bytes
 *
 * All voltages stored as integer × scale to avoid float endian issues:
 *   temp_x10        → divide by 10.0 → °C
 *   vneg_actual_x10 → divide by 10.0 → V
 *   v5_mv           → divide by 1000.0 → V
 *   v28_x10         → divide by 10.0 → V
 *   v40ft_x10       → divide by 10.0 → V
 *   v40in_x10       → divide by 10.0 → V
 */
typedef struct __attribute__((packed)) {
    int16_t  temp_x10;                  /* Temperature × 10   e.g. 375 = 37.5°C  */
    int16_t  hf_in_dbm_x10;             /* RF input  power × 10  e.g. -100=-10.0dBm, 60=6.0dBm */
    int16_t  hf_out_dbm_x10;            /* RF output power × 10  e.g. 540=54.0dBm              */
    int16_t  vneg_actual_x10[PA_COUNT]; /* Measured vneg per PA (7 × 2 = 14 B)   */
    uint16_t v5_mv;                     /* +5V  rail in mV                        */
    uint16_t v28_x10;                   /* +28V rail × 10                         */
    uint16_t v40ft_x10;                 /* 40V_FT × 10                            */
    uint16_t v40in_x10;                 /* 40V_IN × 10                            */
} KDCS_Telemetry_t;                     /* 2+2+2+14+2+2+2+2 = 28 bytes            */

/**
 * MSG_ADC_RESPONSE (0x11)
 * Reply to MSG_READ_ADC_REQ — snapshot at moment of request
 * Payload = 4 bytes
 */
typedef struct __attribute__((packed)) {
    uint16_t hf_in_adc;     /* HF_In  raw ADC                                 */
    uint16_t hf_out_adc;    /* HF_Out raw ADC                                 */
} KDCS_AdcResponse_t;

/**
 * MSG_ACK (0x12)
 * Acknowledge any PC command
 * Payload = 3 bytes
 */
typedef struct __attribute__((packed)) {
    uint8_t ack_msg_id;     /* MSG_ID being acknowledged                      */
    uint8_t ack_seq;        /* SEQ of the frame being acknowledged            */
    uint8_t status;         /* KDCS_STATUS_OK / FAIL / REJECTED / CRC_ERR    */
} KDCS_Ack_t;

/** MSG_VNEG_ECHO (0x13) — same layout as SET_VNEG (8 bytes), echoed back for PC to confirm */
typedef KDCS_SetVneg_t KDCS_VnegEcho_t;

/**
 * MSG_CALIB_RESPONSE (0x14) — same layout as KDCS_CalibAll_t (96 bytes)
 * If MCU flash is blank (never received SET_CALIB_ALL), all bytes are 0x00.
 */
typedef KDCS_CalibAll_t KDCS_CalibResponse_t;

/**
 * MSG_WIPERS_RESPONSE (0x16) — Reply to MSG_READ_WIPERS_REQ
 * Returns current running wiper D-values and Vneg targets for all 7 PAs.
 * Same binary layout as RF_WiperData_t.
 * Payload = 7+1+28 = 36 bytes
 */
typedef struct __attribute__((packed)) {
    uint8_t wipers[PA_COUNT];   /* AD5260 D-values (0–255) per PA             */
    uint8_t _pad;
    float   targets[PA_COUNT];  /* Vneg targets (V) per PA                    */
} KDCS_WipersResponse_t;        /* 36 bytes                                   */

/**
 * MSG_STATUS_RESPONSE (0x0F) — Reply to MSG_READ_STATUS_REQ
 * Payload = 3 bytes
 */
typedef struct __attribute__((packed)) {
    uint8_t basic_params_valid; /* 1 = BasicParams stored in flash         */
    uint8_t calib_valid;        /* 1 = RF calib (pin/pout) stored in flash */
    uint8_t wipers_valid;       /* 1 = Wiper + Vneg targets đã lưu flash   */
} KDCS_StatusResponse_t;

/* =========================================================
 * Parsed frame — output of parser
 * ========================================================= */
typedef struct {
    uint8_t  seq;
    uint8_t  sys_id;
    uint8_t  comp_id;
    uint8_t  msg_id;
    uint8_t  length;
    uint8_t  payload[KDCS_MAX_PAYLOAD];
    uint16_t crc_received;
    bool     crc_ok;
} KDCS_Frame_t;

/* =========================================================
 * Parser state machine
 * ========================================================= */
typedef enum {
    KDCS_STATE_IDLE = 0,
    KDCS_STATE_LENGTH,
    KDCS_STATE_SEQ,
    KDCS_STATE_SYSID,
    KDCS_STATE_COMPID,
    KDCS_STATE_MSGID,
    KDCS_STATE_PAYLOAD,
    KDCS_STATE_CRC_LSB,
    KDCS_STATE_CRC_MSB,
} KDCS_State_t;

typedef struct {
    KDCS_State_t state;
    KDCS_Frame_t frame;
    uint8_t      payload_idx;   /* bytes collected so far  */
    uint8_t      payload_len;   /* total bytes expected    */
    uint16_t     crc_calc;      /* running CRC accumulator */
} KDCS_Parser_t;

/* =========================================================
 * Payload accessor helpers (cast payload bytes to struct)
 * ========================================================= */
static inline const KDCS_BasicParams_t*  KDCS_GetBasicParams (const KDCS_Frame_t *f) { return (const KDCS_BasicParams_t* )f->payload; }
static inline const KDCS_CalibAll_t*     KDCS_GetCalibAll    (const KDCS_Frame_t *f) { return (const KDCS_CalibAll_t*    )f->payload; }
static inline const KDCS_SetVneg_t*      KDCS_GetSetVneg     (const KDCS_Frame_t *f) { return (const KDCS_SetVneg_t*     )f->payload; }
static inline const KDCS_VnegConfirm_t*  KDCS_GetVnegConfirm (const KDCS_Frame_t *f) { return (const KDCS_VnegConfirm_t* )f->payload; }
static inline const KDCS_Telemetry_t*    KDCS_GetTelemetry   (const KDCS_Frame_t *f) { return (const KDCS_Telemetry_t*   )f->payload; }
static inline const KDCS_AdcResponse_t*  KDCS_GetAdcResponse (const KDCS_Frame_t *f) { return (const KDCS_AdcResponse_t* )f->payload; }
static inline const KDCS_Ack_t*          KDCS_GetAck         (const KDCS_Frame_t *f) { return (const KDCS_Ack_t*         )f->payload; }

/* =========================================================
 * Function prototypes
 * ========================================================= */

/* CRC */
uint16_t KDCS_CRC_Update(uint8_t data, uint16_t crc);

/* Frame builders — PC → MCU */
uint16_t KDCS_Build_BasicParams  (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_BasicParams_t  *p);
uint16_t KDCS_Build_ReadAdcReq   (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id);
uint16_t KDCS_Build_CalibAll     (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_CalibAll_t     *p);
uint16_t KDCS_Build_ReadCalibReq (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id);
uint16_t KDCS_Build_SetVneg      (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_SetVneg_t      *p);
uint16_t KDCS_Build_VnegConfirm  (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_VnegConfirm_t  *p);

/* Frame builders — MCU → PC */
uint16_t KDCS_Build_Telemetry      (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_Telemetry_t      *p);
uint16_t KDCS_Build_AdcResponse    (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_AdcResponse_t    *p);
uint16_t KDCS_Build_Ack            (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_Ack_t             *p);
uint16_t KDCS_Build_VnegEcho       (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_VnegEcho_t        *p);
uint16_t KDCS_Build_CalibResponse       (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_CalibResponse_t   *p);
uint16_t KDCS_Build_StatusResponse      (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_StatusResponse_t  *p);
uint16_t KDCS_Build_BasicParamsResponse (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_BasicParams_t     *p);
uint16_t KDCS_Build_WipersResponse      (uint8_t *out, uint8_t seq, uint8_t sys_id, uint8_t comp_id, const KDCS_WipersResponse_t  *p);

/* Parser */
void KDCS_Parser_Init(KDCS_Parser_t *parser);
bool KDCS_Parser_Feed(KDCS_Parser_t *parser, uint8_t byte, KDCS_Frame_t *frame_out);

/* Safety validator — returns true when apply_mask is non-zero (D is always 0..255) */
bool KDCS_Vneg_IsValid(const KDCS_SetVneg_t *p);

#endif /* INC_KDCS_PROTOCOL_H_ */
