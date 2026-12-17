#ifndef __OTA_FLAGS_H
#define __OTA_FLAGS_H

#include "w25q128.h"
#include <stdint.h>

#define FLAGS_BASE_ADDR 0x00C00000

#define FLAGS_SECTOR_SIZE 4096

#define FLAGS_UPGRADE_FLAG (FLAGS_BASE_ADDR + 0x0000)

#define FLAGS_PROTECT_FLAG (FLAGS_BASE_ADDR + 0x0004)

#define FLAGS_CURRENT_VER (FLAGS_BASE_ADDR + 0x0010)

#define FLAGS_NEW_VER (FLAGS_BASE_ADDR + 0x0030)

#define FLAGS_BACKUP_VER (FLAGS_BASE_ADDR + 0x0050)

#define FLAGS_FW_SIZE (FLAGS_BASE_ADDR + 0x0070)

#define FLAGS_BOOT_FAIL_CNT (FLAGS_BASE_ADDR + 0x0080)

#define FLAGS_BACKUP_FW_SIZE (FLAGS_BASE_ADDR + 0x0090)

#define FLAGS_DOWNLOADED_SIZE (FLAGS_BASE_ADDR + 0x0100)

#define FLAGS_TOKEN (FLAGS_BASE_ADDR + 0x0200)

#define FLAGS_FILE_MD5 (FLAGS_BASE_ADDR + 0x0240)

#define UPGRADE_MAGIC_NONE 0x00000000

#define UPGRADE_MAGIC_READY 0xAA55AA55

#define UPGRADE_MAGIC_COMMITTED 0x55AA55AA

#define PROTECT_MAGIC_NONE 0x00000000
#define PROTECT_MAGIC_OK 0xBB66BB66

void Flags_ReadBytes(uint32_t offset, uint8_t *buf, uint16_t len);

void Flags_WriteBytes(uint32_t offset, const uint8_t *data, uint16_t len);

uint32_t Flags_ReadUpgradeFlag(void);
void Flags_SetUpgradeFlag(uint32_t flag);

uint32_t Flags_ReadProtectFlag(void);
void Flags_SetProtectFlag(uint32_t flag);

void Flags_ReadCurrentVer(char *ver_buf);
void Flags_WriteCurrentVer(const char *ver);

void Flags_ReadNewVer(char *ver_buf);
void Flags_WriteNewVer(const char *ver);

void Flags_ReadBackupVer(char *ver_buf);
void Flags_WriteBackupVer(const char *ver);

uint32_t Flags_ReadFwSize(void);
void Flags_WriteFwSize(uint32_t size);

uint32_t Flags_ReadBootFailCnt(void);
void Flags_IncBootFailCnt(void);
void Flags_ClearBootFailCnt(void);

uint32_t Flags_ReadBackupFwSize(void);
void Flags_WriteBackupFwSize(uint32_t size);

uint32_t Flags_ReadDownloadedSize(void);
void Flags_SaveDownloadedSize(uint32_t size);

void Flags_SaveToken(const char *token);
void Flags_ReadToken(char *token_buf);

void Flags_SaveMd5(const char *md5);
void Flags_ReadMd5(char *md5_buf);

void Flags_Format(void);

void Flags_PrintAll(void);

#endif
