#ifndef __W25Q128_H
#define __W25Q128_H

#include "main.h"
#include "spi.h"
#include <stdint.h>

#define W25Q128_CS_LOW()    HAL_GPIO_WritePin(W25Q138_CS_GPIO_Port, W25Q138_CS_Pin, GPIO_PIN_RESET)
#define W25Q128_CS_HIGH()   HAL_GPIO_WritePin(W25Q138_CS_GPIO_Port, W25Q138_CS_Pin, GPIO_PIN_SET)

#define W25X_WriteEnable        0x06
#define W25X_WriteDisable       0x04
#define W25X_ReadStatusReg      0x05
#define W25X_WriteStatusReg     0x01
#define W25X_ReadData           0x03
#define W25X_FastReadData       0x0B
#define W25X_PageProgram        0x02
#define W25X_SectorErase        0x20
#define W25X_BlockErase32K      0x52
#define W25X_BlockErase64K      0xD8
#define W25X_ChipErase          0xC7
#define W25X_ManufactDeviceID   0x90
#define W25X_JedecDeviceID      0x9F

#define W25Q128_PAGE_SIZE       256
#define W25Q128_SECTOR_SIZE     4096
#define W25Q128_BLOCK_32K       32768
#define W25Q128_BLOCK_64K       65536
#define W25Q128_TOTAL_SIZE      16777216
#define W25Q128_JEDEC_ID        0x522118

void     W25Q128_Init(void);
uint32_t W25Q128_ReadJEDEC_ID(void);
uint8_t  W25Q128_ReadStatusReg(void);
void     W25Q128_WriteEnable(void);
void     W25Q128_WaitBusy(void);
void     W25Q128_SectorErase(uint32_t addr);
void     W25Q128_BlockErase_32K(uint32_t addr);
void     W25Q128_BlockErase_64K(uint32_t addr);
void     W25Q128_ChipErase(void);
void     W25Q128_PageWrite(uint32_t addr, uint8_t *buf, uint16_t len);
void     W25Q128_Write(uint32_t addr, uint8_t *buf, uint32_t len);
void     W25Q128_Read(uint32_t addr, uint8_t *buf, uint32_t len);

#endif
