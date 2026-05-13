/**
  ******************************************************************************
  * @file    config.h
  * @brief   Configuration defines and constants
  ******************************************************************************
  */

#ifndef CONFIG_H
#define CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* I2C addresses: HAL requires 7-bit address shifted left by 1 bit (8-bit with LSB=0)
   HAL will automatically set LSB=0 for write, LSB=1 for read */
#define NCT75_I2C_ADDR            (0x48 << 1)  /* Temperature monitor on I2C2, 7-bit addr: 0x48 */
#define RF_OUT_ADC_I2C_ADDR       (0x24 << 1)  /* AD7992 on I2C1, 7-bit addr: 0x24 */
#define RF_IN_ADC_I2C_ADDR        (0x23 << 1)  /* AD7992 on I2C3, 7-bit addr: 0x23 */

/* ADC3 channel mapping for negative voltages */
#define HMC996_VNEG_ADC_CHANNEL        ADC_CHANNEL_15
#define CMPA601C025F_VNEG_ADC_CHANNEL  ADC_CHANNEL_8
#define CGHV96100F2_VNEG_ADC_CHANNEL   ADC_CHANNEL_10
#define CGHV96130F_VNEG_ADC_CHANNEL    ADC_CHANNEL_11
#define CGHV96130F_2_VNEG_ADC_CHANNEL  ADC_CHANNEL_12
#define CGHV96130F_3_VNEG_ADC_CHANNEL  ADC_CHANNEL_13
#define CGHV96130F_4_VNEG_ADC_CHANNEL  ADC_CHANNEL_0

/* ADC2 channel mapping for positive voltages */
#define VD_40V_FT_ADC_CHANNEL       ADC_CHANNEL_14
#define VD_5V_ADC_CHANNEL           ADC_CHANNEL_15
#define VD_40VIN_ADC_CHANNEL        ADC_CHANNEL_8
#define VD_28V_ADC_CHANNEL          ADC_CHANNEL_9

/* Linear conversion: Voltage = Raw * SCALE + OFFSET
   ADC: 12-bit (0-4095), Vref = 3.3V

   ADC3 (Negative voltages):
   - HMC996: VG_PO = 1.5 × V_ADC - 5.0  (V_ADC = raw × 3.3/4095)
   - Others: VG_PO = V_ADC - 5.0

   Formula: VG_PO = raw × SCALE + OFFSET
*/

/* HMC996: VG_PO = 1.5 × (raw × 3.3/4095) - 5.0 */
#define HMC996_VNEG_SCALE         (1.5f * 3.3f / 4095.0f)   /* ~0.001209 */
#define HMC996_VNEG_OFFSET        (-5.0f)

/* CMPA601C025F: VG_PO = (raw × 3.3/4095) - 5.0 */
#define CMPA601C025F_VNEG_SCALE   (3.3f / 4095.0f)          /* ~0.000806 */
#define CMPA601C025F_VNEG_OFFSET  (-5.0f)

/* CGHV96100F2: VG_PO = (raw × 3.3/4095) - 5.0 */
#define CGHV96100F2_VNEG_SCALE    (3.3f / 4095.0f)          /* ~0.000806 */
#define CGHV96100F2_VNEG_OFFSET   (-5.0f)

/* CGHV96130F (4 units): VG_PO = (raw × 3.3/4095) - 5.0 */
#define CGHV96130F_VNEG_SCALE     (3.3f / 4095.0f)          /* ~0.000806 */
#define CGHV96130F_VNEG_OFFSET    (-5.0f)

#define CGHV96130F_2_VNEG_SCALE   (3.3f / 4095.0f)
#define CGHV96130F_2_VNEG_OFFSET  (-5.0f)

#define CGHV96130F_3_VNEG_SCALE   (3.3f / 4095.0f)
#define CGHV96130F_3_VNEG_OFFSET  (-5.0f)

#define CGHV96130F_4_VNEG_SCALE   (3.3f / 4095.0f)
#define CGHV96130F_4_VNEG_OFFSET  (-5.0f)

/* Positive voltage channels conversion
   ADC2: 12-bit (0-4095), Vref = 3.3V

   Voltage divider resistors:
   - 40V_FT (IN14): R_upper=20kΩ, R_lower=1kΩ  → ratio=21:1 → 40V ≈ 1.90V at ADC
   - 40VIN (IN8):   R_upper=20kΩ, R_lower=1kΩ  → ratio=21:1 → 40V ≈ 1.90V at ADC
   - 5V (IN15):     R_upper=1.5kΩ, R_lower=1kΩ → ratio=2.5:1 → 5V ≈ 2.0V  at ADC
   - 28V (IN9):     R_upper=13kΩ, R_lower=1kΩ  → ratio=14:1 → 28V ≈ 2.0V  at ADC

   Formula: V_actual = raw × (3.3/4095) × ratio
*/
#define VD_40V_FT_SCALE             (21.0f * 3.3f / 4095.0f)   /* ~0.01693, R_upper=20k R_lower=1k */
#define VD_40V_FT_OFFSET            (0.0f)

#define VD_5V_SCALE                 (2.5f * 3.3f / 4095.0f)    /* ~0.00201, R_upper=1.5k R_lower=1k */
#define VD_5V_OFFSET                (0.0f)

#define VD_40VIN_SCALE              (21.0f * 3.3f / 4095.0f)   /* ~0.01693, R_upper=20k R_lower=1k */
#define VD_40VIN_OFFSET             (0.0f)

#define VD_28V_SCALE                (14.0f * 3.3f / 4095.0f)   /* ~0.01128, R_upper=13k R_lower=1k */
#define VD_28V_OFFSET               (0.0f)

/* Safety limits for negative voltages */
#define HMC996_VNEG_MIN           (-5.0f)
#define HMC996_VNEG_MAX           (-0.5f)

#define CMPA601C025F_VNEG_MIN     (-5.0f)
#define CMPA601C025F_VNEG_MAX     (-2.0f)

#define CGHV96100F2_VNEG_MIN      (-5.0f)
#define CGHV96100F2_VNEG_MAX      (-2.0f)

#define CGHV96130F_VNEG_MIN       (-5.0f)
#define CGHV96130F_VNEG_MAX       (-2.0f)

#define CGHV96130F_2_VNEG_MIN     (-5.0f)
#define CGHV96130F_2_VNEG_MAX     (-2.0f)

#define CGHV96130F_3_VNEG_MIN     (-5.0f)
#define CGHV96130F_3_VNEG_MAX     (-2.0f)

#define CGHV96130F_4_VNEG_MIN     (-5.0f)
#define CGHV96130F_4_VNEG_MAX     (-2.0f)

/* Safety limits for positive voltages
 * Wide ranges for F411 test (fake ADC values always pass).
 * Tighten to real limits once hardware is validated. */
#define VD_40V_FT_MIN  (0.0f)
#define VD_40V_FT_MAX  (100.0f)
#define VD_5V_MIN      (0.0f)
#define VD_5V_MAX      (100.0f)
#define VD_40VIN_MIN   (0.0f)
#define VD_40VIN_MAX   (100.0f)
#define VD_28V_MIN     (0.0f)
#define VD_28V_MAX     (100.0f)

/* RF power monitoring configuration */
/* Set to 1 to enable monitoring for that channel, 0 to disable
   Note: Only channel 1 (first channel, channel 0 in code) is used (VIN2/REFIN connected to +5V as reference) */
#define RF_IN_USE_CH0              (1)      /* RF_IN channel 1 (first channel) monitoring (VIN2/REFIN = +5V) */
#define RF_IN_USE_CH1              (0)      /* RF_IN channel 2 (second channel) not used */
#define RF_OUT_USE_CH0             (1)      /* RF_OUT channel 1 (first channel) monitoring (VIN2/REFIN = +5V) */
#define RF_OUT_USE_CH1             (0)      /* RF_OUT channel 2 (second channel) not used */

/* RF power monitoring limits (12-bit ADC raw values: 0-4095, placeholders - edit as needed) */
#define RF_IN_CH0_MIN              (0U)      /* RF_IN channel 0 minimum */
#define RF_IN_CH0_MAX              (4095U)    /* RF_IN channel 0 maximum */
#define RF_IN_CH1_MIN              (0U)      /* RF_IN channel 1 minimum */
#define RF_IN_CH1_MAX              (4095U)    /* RF_IN channel 1 maximum */

#define RF_OUT_CH0_MIN             (0U)      /* RF_OUT channel 0 minimum */
#define RF_OUT_CH0_MAX             (4095U)    /* RF_OUT channel 0 maximum */
#define RF_OUT_CH1_MIN             (0U)      /* RF_OUT channel 1 minimum */
#define RF_OUT_CH1_MAX             (4095U)    /* RF_OUT channel 1 maximum */

/* AD5260 D-value → V_gate conversion per PA
   V_gate(D) = V_B - Swing × D / 256
   Swing = V_B − (−5.0) = V_B + 5.0
   D=0   → wiper at B → V_gate = V_B  (least negative, highest gate)
   D=255 → wiper at A → V_gate ≈ −5 V (most  negative, PA near cutoff)  */
#define HMC996_VNEG_VB            (-0.455f)   /* R_ext=2kΩ,    V_B=−0.455 V  */
#define HMC996_VNEG_SWING         ( 4.545f)   /* ΔV=17.75 mV/step            */

#define CMPA601C025F_VNEG_VB      (-2.500f)   /* R_ext=20kΩ,   V_B=−2.500 V  */
#define CMPA601C025F_VNEG_SWING   ( 2.500f)   /* ΔV=9.77  mV/step            */

#define CGHV96100F2_VNEG_VB       (-2.802f)   /* R_ext=25.5kΩ, V_B=−2.802 V  */
#define CGHV96100F2_VNEG_SWING    ( 2.198f)   /* ΔV=8.59  mV/step            */

#define CGHV96130F_VNEG_VB        (-2.802f)   /* R_ext=25.5kΩ, V_B=−2.802 V  */
#define CGHV96130F_VNEG_SWING     ( 2.198f)   /* ΔV=8.59  mV/step            */

/* AD5260 initial wiper values (0-255, placeholders - edit as needed) */
#define AD5260_1_INIT_WIPER    128  /* HMC996 */
#define AD5260_2_INIT_WIPER    128  /* CMPA601C025F */
#define AD5260_3_INIT_WIPER    128  /* CGHV96100F2 */
#define AD5260_4_INIT_WIPER    128  /* CGHV96130F 4 */
#define AD5260_5_INIT_WIPER    128  /* CGHV96130F 5 */
#define AD5260_6_INIT_WIPER    128  /* CGHV96130F 6 */
#define AD5260_7_INIT_WIPER    128  /* CGHV96130F 7 */

/*  Voltage target */
#define HMC996_VNEG_TARGET        (-2.5f)
#define CMPA601C025F_VNEG_TARGET  (-5.0f)
#define CGHV96100F2_VNEG_TARGET   (-5.0f)
#define CGHV96130F_VNEG_TARGET    (-5.0f)
#define CGHV96130F_2_VNEG_TARGET  (-5.0f)
#define CGHV96130F_3_VNEG_TARGET  (-5.0f)
#define CGHV96130F_4_VNEG_TARGET  (-5.0f)

/* Maximum temperature threshold */
#define MAX_TEMP_THRESHOLD 100.0f

/* ADC validation thresholds - detect sensor failure */
#define ADC_MIN_VALID  100U   /* Below this: likely shorted to GND or disconnected */
#define ADC_MAX_VALID  4000U  /* Above this: likely shorted to VCC (max 4095 for 12-bit) */

/* I2C, SPI Reliability Config */
#define I2C_MAX_RETRIES     3
#define I2C_RETRY_DELAY_MS  2
#define SPI_MAX_RETRIES     3
#define SPI_RETRY_DELAY_MS  2
/* Generic helper macros */
#define ARRAY_SIZE(x)             (sizeof(x) / sizeof((x)[0]))

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_H */
