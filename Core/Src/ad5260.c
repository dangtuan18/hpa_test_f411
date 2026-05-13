/*
 * ad5260.c — simulated driver for F411 test build
 *
 * Real AD5260 requires SPI (SPI4/SPI5 not routable on F411 LQFP64).
 * Fake implementation only toggles the CS GPIO so control signals are
 * visible on a logic analyser; no actual SPI byte is sent.
 * Replace with the real implementation when hardware is available.
 *
 * F429 → F411 NSS pin remapping:
 *   SPI4_NSS PE11 → PC10  (HMC996)
 *   SPI5_NSS PF6  → PC11  (CGHV96130F_4)
 *   PD1           → PA11  (CGHV96130F_1, AD5260_CS_4)
 *   PD0           → PA12  (CGHV96130F_2, AD5260_CS_5)
 *   PD2           → PA15  (CGHV96130F_3, AD5260_CS_6)
 */

#include "ad5260.h"
#include "config.h"
#include "debug_log.h"

HAL_StatusTypeDef AD5260_Write(void *hspi,
                                GPIO_TypeDef *csPort,
                                uint16_t csPin,
                                uint8_t wiperValue)
{
    (void)hspi;
    (void)wiperValue;

    /* Toggle CS so the wiper write is visible on a scope / logic analyser */
    HAL_GPIO_WritePin(csPort, csPin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(csPort, csPin, GPIO_PIN_SET);
    return HAL_OK;
}

HAL_StatusTypeDef AD5260_Write_Retry(void *hspi,
                                      GPIO_TypeDef *csPort,
                                      uint16_t csPin,
                                      uint8_t wiperValue)
{
    return AD5260_Write(hspi, csPort, csPin, wiperValue);
}
