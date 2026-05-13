/*
 * kdcs_protocol.c
 *
 *  Created on: May 11, 2026
 *      Author: vtx
 */

/**
 * @file    kdcs_protocol.c
 * @brief   KDCS Power Amplifier Module — protocol implementation (MCU side)
 */

#include "kdcs_protocol.h"
#include "main.h"
#include "config.h"
#include <string.h>

//extern UART_HandleTypeDef huart3;

/* Pending vneg for 2-step SET_VNEG → ECHO → CONFIRM flow */
//static KDCS_SetVneg_t s_pending_vneg;
//static uint8_t        s_pending_seq;
//static bool           s_pending_valid = false;

/* =========================================================
 * CRC-16
 * Ported 1:1 from C# CalculateCRC
 * Init  : 0xFFFF
 * Covers: all bytes EXCEPT STX (0xFE)
 *         i.e. LEN, SEQ, SYS_ID, COMP_ID, MSG_ID, DATA[0..N-1]
 * Output: 16-bit, LSB sent first then MSB
 * ========================================================= */
uint16_t KDCS_CRC_Update(uint8_t data, uint16_t crc)
{
    uint8_t tmp;
    tmp  = (uint8_t)(data ^ (crc & 0xFF));      /* XOR data with low byte of CRC   */
    tmp ^= (uint8_t)(tmp << 4);                  /* XOR with self shifted left 4    */
    crc  = (uint16_t)( (crc >> 8)
                      ^ ((uint16_t)tmp << 8)
                      ^ ((uint16_t)tmp << 3)
                      ^ (tmp >> 4) );
    return crc;
}

/* =========================================================
 * Internal: generic frame builder
 *
 * Frame layout:
 *   out[0]           = STX  (0xFE)
 *   out[1]           = LEN  (= payload_len)
 *   out[2]           = SEQ
 *   out[3]           = SYS_ID
 *   out[4]           = COMP_ID
 *   out[5]           = MSG_ID
 *   out[6..6+N-1]    = payload bytes
 *   out[6+N]         = CRC LSB
 *   out[6+N+1]       = CRC MSB
 *
 * Returns: total frame length in bytes
 * ========================================================= */
static uint16_t build_frame(uint8_t *out,
                             uint8_t seq,
                             uint8_t sys_id,
                             uint8_t comp_id,
                             uint8_t msg_id,
                             const uint8_t *payload,
                             uint8_t payload_len)
{
    /* Header */
    out[0] = KDCS_STX;
    out[1] = payload_len;
    out[2] = seq;
    out[3] = sys_id;
    out[4] = comp_id;
    out[5] = msg_id;

    /* Payload */
    if (payload && payload_len > 0) {
        memcpy(&out[6], payload, payload_len);
    }

    /* CRC over out[1 .. 6+payload_len-1], STX excluded */
    uint16_t crc     = KDCS_CRC_INIT;
    uint8_t  crc_end = 6 + payload_len;
    for (uint8_t i = 1; i < crc_end; i++) {
        crc = KDCS_CRC_Update(out[i], crc);
    }

    out[crc_end]     = (uint8_t)(crc & 0xFF);         /* CRC LSB */
    out[crc_end + 1] = (uint8_t)((crc >> 8) & 0xFF);  /* CRC MSB */

    return (uint16_t)(crc_end + KDCS_CRC_LEN);
}

/* =========================================================
 * Frame builders — PC → MCU
 * ========================================================= */

/** MSG_SET_BASIC_PARAMS (0x01) — Nạp tham số cơ bản lần 1 */
uint16_t KDCS_Build_BasicParams(uint8_t *out, uint8_t seq,
                                 uint8_t sys_id, uint8_t comp_id,
                                 const KDCS_BasicParams_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_SET_BASIC_PARAMS,
                       (const uint8_t *)p, sizeof(KDCS_BasicParams_t));
}

/** MSG_READ_ADC_REQ (0x02) — Yêu cầu đọc ADC HF_In / HF_Out, no payload */
uint16_t KDCS_Build_ReadAdcReq(uint8_t *out, uint8_t seq,
                                uint8_t sys_id, uint8_t comp_id)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_READ_ADC_REQ, NULL, 0);
}

/** MSG_SET_CALIB_ALL (0x03) — Nạp calib công suất đầu vào (9 pts) + đầu ra (15 pts) */
uint16_t KDCS_Build_CalibAll(uint8_t *out, uint8_t seq,
                              uint8_t sys_id, uint8_t comp_id,
                              const KDCS_CalibAll_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_SET_CALIB_ALL,
                       (const uint8_t *)p, sizeof(KDCS_CalibAll_t));
}

/** MSG_READ_CALIB_REQ (0x04) — Yêu cầu đọc bảng calib, no payload */
uint16_t KDCS_Build_ReadCalibReq(uint8_t *out, uint8_t seq,
                                  uint8_t sys_id, uint8_t comp_id)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_READ_CALIB_REQ, NULL, 0);
}

/**
 * MSG_SET_VNEG (0x05) — Yêu cầu cài điện áp âm cho 7 PA
 * MCU sẽ KHÔNG apply ngay — phải echo lại và chờ CONFIRM
 */
uint16_t KDCS_Build_SetVneg(uint8_t *out, uint8_t seq,
                              uint8_t sys_id, uint8_t comp_id,
                              const KDCS_SetVneg_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_SET_VNEG,
                       (const uint8_t *)p, sizeof(KDCS_SetVneg_t));
}

/** MSG_VNEG_CONFIRM (0x06) — PC xác nhận sau khi nhận VNEG_ECHO */
uint16_t KDCS_Build_VnegConfirm(uint8_t *out, uint8_t seq,
                                  uint8_t sys_id, uint8_t comp_id,
                                  const KDCS_VnegConfirm_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_VNEG_CONFIRM,
                       (const uint8_t *)p, sizeof(KDCS_VnegConfirm_t));
}

/* =========================================================
 * Frame builders — MCU → PC
 * ========================================================= */

/** MSG_TELEMETRY (0x10) — Gửi dữ liệu giám sát định kỳ */
uint16_t KDCS_Build_Telemetry(uint8_t *out, uint8_t seq,
                               uint8_t sys_id, uint8_t comp_id,
                               const KDCS_Telemetry_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_TELEMETRY,
                       (const uint8_t *)p, sizeof(KDCS_Telemetry_t));
}

/** MSG_ADC_RESPONSE (0x11) — Trả về ADC HF_In và HF_Out khi PC yêu cầu */
uint16_t KDCS_Build_AdcResponse(uint8_t *out, uint8_t seq,
                                  uint8_t sys_id, uint8_t comp_id,
                                  const KDCS_AdcResponse_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_ADC_RESPONSE,
                       (const uint8_t *)p, sizeof(KDCS_AdcResponse_t));
}

/** MSG_ACK (0x12) — Xác nhận một lệnh từ PC */
uint16_t KDCS_Build_Ack(uint8_t *out, uint8_t seq,
                         uint8_t sys_id, uint8_t comp_id,
                         const KDCS_Ack_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_ACK,
                       (const uint8_t *)p, sizeof(KDCS_Ack_t));
}

/** MSG_VNEG_ECHO (0x13) — Echo lại giá trị vneg trước khi apply, chờ CONFIRM */
uint16_t KDCS_Build_VnegEcho(uint8_t *out, uint8_t seq,
                               uint8_t sys_id, uint8_t comp_id,
                               const KDCS_VnegEcho_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_VNEG_ECHO,
                       (const uint8_t *)p, sizeof(KDCS_VnegEcho_t));
}

/** MSG_CALIB_RESPONSE (0x14) — Trả bảng calib 96 bytes (sparse table) cho PC */
uint16_t KDCS_Build_CalibResponse(uint8_t *out, uint8_t seq,
                                   uint8_t sys_id, uint8_t comp_id,
                                   const KDCS_CalibResponse_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_CALIB_RESPONSE,
                       (const uint8_t *)p, sizeof(KDCS_CalibResponse_t));
}

/** MSG_STATUS_RESPONSE (0x0F) — Trả về trạng thái flash khi PC kết nối */
uint16_t KDCS_Build_StatusResponse(uint8_t *out, uint8_t seq,
                                    uint8_t sys_id, uint8_t comp_id,
                                    const KDCS_StatusResponse_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_STATUS_RESPONSE,
                       (const uint8_t *)p, sizeof(KDCS_StatusResponse_t));
}

/** MSG_BASIC_PARAMS_RESPONSE (0x15) — Trả về tham số cơ bản khi PC yêu cầu */
uint16_t KDCS_Build_BasicParamsResponse(uint8_t *out, uint8_t seq,
                                         uint8_t sys_id, uint8_t comp_id,
                                         const KDCS_BasicParams_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_BASIC_PARAMS_RESPONSE,
                       (const uint8_t *)p, sizeof(KDCS_BasicParams_t));
}

/** MSG_WIPERS_RESPONSE (0x16) — Trả về wiper D-values và Vneg targets hiện tại */
uint16_t KDCS_Build_WipersResponse(uint8_t *out, uint8_t seq,
                                    uint8_t sys_id, uint8_t comp_id,
                                    const KDCS_WipersResponse_t *p)
{
    return build_frame(out, seq, sys_id, comp_id,
                       MSG_WIPERS_RESPONSE,
                       (const uint8_t *)p, sizeof(KDCS_WipersResponse_t));
}

/* =========================================================
 * Safety: validate vneg command before applying
 * D-values are uint8 so always 0..255; reject only if mask is empty
 * ========================================================= */
bool KDCS_Vneg_IsValid(const KDCS_SetVneg_t *p)
{
    return (p->apply_mask != 0);
}

/* =========================================================
 * Parser — byte-by-byte state machine
 *
 * Feed bytes one at a time (e.g. from UART RX interrupt).
 * Returns true when a complete frame is assembled.
 * Always check frame_out->crc_ok before using the frame.
 * ========================================================= */

void KDCS_Parser_Init(KDCS_Parser_t *parser)
{
    memset(parser, 0, sizeof(KDCS_Parser_t));
    parser->state = KDCS_STATE_IDLE;
}

bool KDCS_Parser_Feed(KDCS_Parser_t *parser, uint8_t byte, KDCS_Frame_t *frame_out)
{
    switch (parser->state) {

        /* Wait for start byte */
        case KDCS_STATE_IDLE:
            if (byte == KDCS_STX) {
                memset(&parser->frame, 0, sizeof(KDCS_Frame_t));
                parser->crc_calc    = KDCS_CRC_INIT;
                parser->payload_idx = 0;
                parser->state       = KDCS_STATE_LENGTH;
            }
            break;

        /* Payload length — 0 is valid (e.g. MSG_READ_ADC_REQ) */
        case KDCS_STATE_LENGTH:
            if (byte > KDCS_MAX_PAYLOAD) {
                parser->state = KDCS_STATE_IDLE;    /* invalid length, reset */
                break;
            }
            parser->frame.length = byte;
            parser->payload_len  = byte;
            parser->crc_calc     = KDCS_CRC_Update(byte, parser->crc_calc);
            parser->state        = KDCS_STATE_SEQ;
            break;

        /* Sequence number */
        case KDCS_STATE_SEQ:
            parser->frame.seq = byte;
            parser->crc_calc  = KDCS_CRC_Update(byte, parser->crc_calc);
            parser->state     = KDCS_STATE_SYSID;
            break;

        /* System ID (MCU ID) */
        case KDCS_STATE_SYSID:
            parser->frame.sys_id = byte;
            parser->crc_calc     = KDCS_CRC_Update(byte, parser->crc_calc);
            parser->state        = KDCS_STATE_COMPID;
            break;

        /* Component ID */
        case KDCS_STATE_COMPID:
            parser->frame.comp_id = byte;
            parser->crc_calc      = KDCS_CRC_Update(byte, parser->crc_calc);
            parser->state         = KDCS_STATE_MSGID;
            break;

        /* Message ID — skip payload state when no payload bytes expected */
        case KDCS_STATE_MSGID:
            parser->frame.msg_id = byte;
            parser->crc_calc     = KDCS_CRC_Update(byte, parser->crc_calc);
            parser->state = (parser->payload_len == 0) ? KDCS_STATE_CRC_LSB
                                                        : KDCS_STATE_PAYLOAD;
            break;

        /* Payload bytes, accumulate until payload_len reached */
        case KDCS_STATE_PAYLOAD:
            parser->frame.payload[parser->payload_idx++] = byte;
            parser->crc_calc = KDCS_CRC_Update(byte, parser->crc_calc);
            if (parser->payload_idx >= parser->payload_len) {
                parser->state = KDCS_STATE_CRC_LSB;
            }
            break;

        /* CRC low byte */
        case KDCS_STATE_CRC_LSB:
            parser->frame.crc_received = byte;      /* store LSB */
            parser->state = KDCS_STATE_CRC_MSB;
            break;

        /* CRC high byte — frame complete */
        case KDCS_STATE_CRC_MSB:
            parser->frame.crc_received |= ((uint16_t)byte << 8);
            parser->frame.crc_ok = (parser->frame.crc_received == parser->crc_calc);
            parser->state = KDCS_STATE_IDLE;

            if (frame_out) {
                *frame_out = parser->frame;
            }
            return true;    /* caller must check frame_out->crc_ok */

        default:
            parser->state = KDCS_STATE_IDLE;
            break;
    }

    return false;
}
