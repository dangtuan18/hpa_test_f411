/*
 * eeprom_emulator_config.h — F411RE (Nucleo) configuration
 *
 * F429 used Sector 23 of dual-bank 2 MB flash (FLASH_BANK_2, 0x081E0000).
 * F411RE has single-bank 512 KB flash; last sector is Sector 7 (128 KB):
 *   Sector 7 : 0x08060000 – 0x0807FFFF  (128 KB)
 */

#ifndef INC_EEPROM_EMULATOR_CONFIG_H_
#define INC_EEPROM_EMULATOR_CONFIG_H_

#ifdef __cplusplus
 extern "C" {
#endif

#define EE_PAGE_SECTOR_SIZE_1K            (1024 * 1)
#define EE_PAGE_SECTOR_SIZE_2K            (1024 * 2)
#define EE_PAGE_SECTOR_SIZE_4K            (1024 * 4)
#define EE_PAGE_SECTOR_SIZE_8K            (1024 * 8)
#define EE_PAGE_SECTOR_SIZE_16K           (1024 * 16)
#define EE_PAGE_SECTOR_SIZE_32K           (1024 * 32)
#define EE_PAGE_SECTOR_SIZE_64K           (1024 * 64)
#define EE_PAGE_SECTOR_SIZE_128K          (1024 * 128)
#define EE_PAGE_SECTOR_SIZE_256K          (1024 * 256)

/*---------- EE_MANUAL_CONFIG  -----------*/
#define EE_MANUAL_CONFIG      1

/*---------- EE_SELECTED_PAGE_SECTOR_NUMBER  -----------*/
#define EE_SELECTED_PAGE_SECTOR_NUMBER      7   /* last sector of F411RE 512 KB flash */

/*---------- EE_SELECTED_PAGE_SECTOR_SIZE  -----------*/
#define EE_SELECTED_PAGE_SECTOR_SIZE      EE_PAGE_SECTOR_SIZE_128K

/*---------- EE_SELECTED_BANK  -----------*/
#define EE_SELECTED_BANK      FLASH_BANK_1   /* F411 is single-bank */

/*---------- EE_SELECTED_ADDRESS  -----------*/
#define EE_SELECTED_ADDRESS      0x08060000  /* Sector 7 start address */

#ifdef __cplusplus
}
#endif

#endif /* INC_EEPROM_EMULATOR_CONFIG_H_ */
