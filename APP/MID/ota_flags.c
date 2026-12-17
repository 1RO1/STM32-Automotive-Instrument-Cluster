#include "ota_flags.h"
#include <stdio.h>
#include <string.h>

static uint8_t sector_buf[FLAGS_SECTOR_SIZE];

void Flags_ReadBytes(uint32_t offset, uint8_t *buf, uint16_t len)
{
    W25Q128_Read(FLAGS_BASE_ADDR + offset, buf, len);
}

void Flags_WriteBytes(uint32_t offset, const uint8_t *data, uint16_t len)
{
    uint32_t off = offset;

    W25Q128_Read(FLAGS_BASE_ADDR, sector_buf, FLAGS_SECTOR_SIZE);

    for (uint16_t i = 0; i < len; i++)
    {
        sector_buf[off + i] = data[i];
    }

    W25Q128_SectorErase(FLAGS_BASE_ADDR);

    W25Q128_Write(FLAGS_BASE_ADDR, sector_buf, FLAGS_SECTOR_SIZE);
}

uint32_t Flags_ReadUpgradeFlag(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0000, (uint8_t *)&val, 4);
    return val;
}

void Flags_SetUpgradeFlag(uint32_t flag)
{
    Flags_WriteBytes(0x0000, (const uint8_t *)&flag, 4);
}

uint32_t Flags_ReadProtectFlag(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0004, (uint8_t *)&val, 4);
    return val;
}

void Flags_SetProtectFlag(uint32_t flag)
{
    Flags_WriteBytes(0x0004, (const uint8_t *)&flag, 4);
}

void Flags_ReadCurrentVer(char *ver_buf)
{
    Flags_ReadBytes(0x0010, (uint8_t *)ver_buf, 24);
    ver_buf[23] = '\0';
}

void Flags_WriteCurrentVer(const char *ver)
{
    uint8_t buf[24] = {0};
    if (ver)
    {
        strncpy((char *)buf, ver, 23);
    }
    Flags_WriteBytes(0x0010, buf, 24);
}

void Flags_ReadNewVer(char *ver_buf)
{
    Flags_ReadBytes(0x0030, (uint8_t *)ver_buf, 24);
    ver_buf[23] = '\0';
}

void Flags_WriteNewVer(const char *ver)
{
    uint8_t buf[24] = {0};
    if (ver)
    {
        strncpy((char *)buf, ver, 23);
    }
    Flags_WriteBytes(0x0030, buf, 24);
}

void Flags_ReadBackupVer(char *ver_buf)
{
    Flags_ReadBytes(0x0050, (uint8_t *)ver_buf, 24);
    ver_buf[23] = '\0';
}

void Flags_WriteBackupVer(const char *ver)
{
    uint8_t buf[24] = {0};
    if (ver)
    {
        strncpy((char *)buf, ver, 23);
    }
    Flags_WriteBytes(0x0050, buf, 24);
}

uint32_t Flags_ReadFwSize(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0070, (uint8_t *)&val, 4);
    return val;
}

void Flags_WriteFwSize(uint32_t size)
{
    Flags_WriteBytes(0x0070, (const uint8_t *)&size, 4);
}

uint32_t Flags_ReadBootFailCnt(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0080, (uint8_t *)&val, 4);
    return val;
}

void Flags_IncBootFailCnt(void)
{
    uint32_t cnt = Flags_ReadBootFailCnt();
    cnt++;
    Flags_WriteBytes(0x0080, (const uint8_t *)&cnt, 4);
}

void Flags_ClearBootFailCnt(void)
{
    uint32_t zero = 0;
    Flags_WriteBytes(0x0080, (const uint8_t *)&zero, 4);
}

uint32_t Flags_ReadBackupFwSize(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0090, (uint8_t *)&val, 4);
    return val;
}

void Flags_WriteBackupFwSize(uint32_t size)
{
    Flags_WriteBytes(0x0090, (const uint8_t *)&size, 4);
}

uint32_t Flags_ReadDownloadedSize(void)
{
    uint32_t val;
    Flags_ReadBytes(0x0100, (uint8_t *)&val, 4);
    return val;
}

void Flags_SaveDownloadedSize(uint32_t size)
{
    Flags_WriteBytes(0x0100, (const uint8_t *)&size, 4);
}

void Flags_SaveToken(const char *token)
{
    uint8_t buf[64] = {0};
    if (token)
    {
        strncpy((char *)buf, token, 63);
    }
    Flags_WriteBytes(0x0200, buf, 64);
}

void Flags_ReadToken(char *token_buf)
{
    Flags_ReadBytes(0x0200, (uint8_t *)token_buf, 64);
    token_buf[63] = '\0';
}

void Flags_SaveMd5(const char *md5)
{
    uint8_t buf[33] = {0};
    if (md5)
    {
        strncpy((char *)buf, md5, 32);
    }
    Flags_WriteBytes(0x0240, buf, 33);
}

void Flags_ReadMd5(char *md5_buf)
{
    Flags_ReadBytes(0x0240, (uint8_t *)md5_buf, 33);
    md5_buf[32] = '\0';
}

void Flags_Format(void)
{
    W25Q128_SectorErase(FLAGS_BASE_ADDR);
}

void Flags_PrintAll(void)
{
    char ver[25];
    char token[65];
    char md5[34];

    printf("\r\n========== OTA 标志区内容 ==========\r\n");

    uint32_t upgrade = Flags_ReadUpgradeFlag();
    printf("  upgrade_flag    = 0x%08X", (unsigned int)upgrade);
    if (upgrade == UPGRADE_MAGIC_NONE)
        printf(" (无升级)");
    else if (upgrade == UPGRADE_MAGIC_READY)
        printf(" (新固件就绪)");
    else if (upgrade == UPGRADE_MAGIC_COMMITTED)
        printf(" (已搬运待确认)");
    else
        printf(" (异常值!)");
    printf("\r\n");

    uint32_t protect = Flags_ReadProtectFlag();
    printf("  protect_flag    = 0x%08X", (unsigned int)protect);
    if (protect == PROTECT_MAGIC_NONE)
        printf(" (未确认)");
    else if (protect == PROTECT_MAGIC_OK)
        printf(" (已确认)");
    else
        printf(" (异常值!)");
    printf("\r\n");

    Flags_ReadCurrentVer(ver);
    printf("  current_ver     = \"%s\"\r\n", ver);

    Flags_ReadNewVer(ver);
    printf("  new_ver         = \"%s\"\r\n", ver);

    Flags_ReadBackupVer(ver);
    printf("  backup_ver      = \"%s\"\r\n", ver);

    printf("  fw_size         = %lu bytes\r\n", (unsigned long)Flags_ReadFwSize());
    printf("  boot_fail_cnt   = %lu\r\n", (unsigned long)Flags_ReadBootFailCnt());
    printf("  downloaded_size = %lu bytes\r\n", (unsigned long)Flags_ReadDownloadedSize());

    Flags_ReadToken(token);
    printf("  token           = \"%s\"\r\n", token);

    Flags_ReadMd5(md5);
    printf("  file_md5        = \"%s\"\r\n", md5);

    printf("=====================================\r\n\r\n");
}
