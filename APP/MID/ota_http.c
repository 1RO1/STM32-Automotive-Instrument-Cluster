#include "ota_http.h"
#include "md5.h"

extern UART_HandleTypeDef huart6;

OTA_TaskInfo ota_task = {0};

volatile uint8_t ota_download_progress = 0;

#define TCP_RETRY_MAX 10

#define CHUNK_RETRY_MAX 10

#define HTTP_TIMEOUT_DEF 10000

#define HTTP_TIMEOUT_DOWN 15000

#define FLASH_SECTOR_SIZE 4096

static OTA_Result OTA_TCP_Connect(void);
static OTA_Result OTA_SendRequest(const char *request, uint32_t timeout_ms);

void OTA_ESP_EnterCmdMode(void)
{

    HAL_UART_AbortReceive(&huart6);

    if (huart6.Instance)
    {
        __HAL_UART_CLEAR_PEFLAG(&huart6);
    }

    while (__HAL_UART_GET_FLAG(&huart6, UART_FLAG_RXNE))
    {
        (void)READ_REG(huart6.Instance->DR);
    }

    vTaskDelay(pdMS_TO_TICKS(1000));

    HAL_UART_Transmit(&huart6, (uint8_t *)"+++", 3, 100);

    vTaskDelay(pdMS_TO_TICKS(1000));

    ESP_SendCmd("AT\r\n", "OK", 2000);

    vTaskDelay(pdMS_TO_TICKS(200));
}

void OTA_ESP_CloseAllTCP(void)
{

    for (int id = 0; id < 5; id++)
    {
        char cmd[16];
        sprintf(cmd, "AT+CIPCLOSE=%d\r\n", id);
        ESP_ACK ack = ESP_SendCmd(cmd, "OK", 1000);
        if (ack != ESP_OK)
        {

        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }

    ESP_ACK ack;
    for (int i = 0; i < 3; i++)
    {
        ack = ESP_SendCmd("AT+CIPMUX=0\r\n", "OK", 2000);
        if (ack == ESP_OK)
            break;

        vTaskDelay(pdMS_TO_TICKS(500));
    }
    vTaskDelay(pdMS_TO_TICKS(100));
}

void OTA_ESP_Cleanup(void)
{
    OTA_ESP_EnterCmdMode();
    OTA_ESP_CloseAllTCP();
}

static OTA_Result OTA_TCP_Connect(void)
{

    ESP_SendCmd("AT+CIPCLOSE\r\n", "O", 1000);
    vTaskDelay(pdMS_TO_TICKS(200));

    for (int i = 0; i < TCP_RETRY_MAX; i++)
    {

        ESP_ACK ack = ESP_Connect_TCP(OTA_SERVER_IP, OTA_SERVER_PORT, 10000);
        if (ack == ESP_OK)
        {

            return OTA_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    printf("[OTA] TCP connect FAILED\r\n");
    return OTA_ERR_TCP;
}

void OTA_Disconnect(void)
{

    ESP_SendCmd("AT+CIPCLOSE\r\n", "O", 1000);
}

static OTA_Result OTA_SendRequest(const char *request, uint32_t timeout_ms)
{

    tcp_rx_flag = 0;
    memset(TCPdata, 0, sizeof(TCPdata));

    Start_Recv();
    vTaskDelay(pdMS_TO_TICKS(20));

    if (ESP_SendToTCPServer(request, 5000) != ESP_OK)
    {
        printf("[OTA] HTTP send failed\r\n");
        return OTA_ERR_SEND;
    }

    if (tcp_rx_flag)
    {
        tcp_rx_flag = 0;
        return OTA_OK;
    }

    Start_Recv();

    tcp_rx_flag = 0;
    vTaskDelay(pdMS_TO_TICKS(50));

    uint32_t t_start = HAL_GetTick();
    while ((HAL_GetTick() - t_start) < timeout_ms)
    {
        if (tcp_rx_flag)
        {
            tcp_rx_flag = 0;
            return OTA_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(10));

    }

    printf("[OTA] Timeout %lums, rx=%d\r\n",
           (unsigned long)timeout_ms, esp_rx_complete);
    return OTA_ERR_TIMEOUT;
}

static OTA_Result OTA_DoReportVersion(void)
{
    OTA_Result ret;

    char request[512];
    char json_body[64];

    snprintf(json_body, sizeof(json_body),
             "{\"s_version\":\"%s\", \"f_version\": \"%s\"}",
             OTA_VERSION_STR, OTA_VERSION_STR);

    snprintf(request, sizeof(request),
             "POST /fuse-ota/%s/%s/version HTTP/1.1\r\n"
             "Content-Type: application/json\r\n"
             "Authorization: %s\r\n"
             "host:%s\r\n"
             "Content-Length:%d\r\n"
             "\r\n"
             "%s",
             OTA_PRODUCT_ID, OTA_DEVICE_NAME,
             OTA_AUTHORIZATION,
             OTA_SERVER_IP,
             (int)strlen(json_body),
             json_body);

    ret = OTA_SendRequest(request, HTTP_TIMEOUT_DEF);
    if (ret != OTA_OK)
        return ret;

    if (strstr(TCPdata, "\"msg\":\"succ\""))
        return OTA_OK;

    printf("[OTA] Version report FAIL\r\n");
    return OTA_ERR_PARSE;
}

static OTA_Result OTA_DoCheckTask(void)
{
    OTA_Result ret;

    char request[384];
    char *p;

    snprintf(request, sizeof(request),
             "GET /fuse-ota/%s/%s/check?type=2&version=%s HTTP/1.1\r\n"
             "Authorization: %s\r\n"
             "host:%s\r\n"
             "\r\n",
             OTA_PRODUCT_ID, OTA_DEVICE_NAME, OTA_VERSION_NUM,
             OTA_AUTHORIZATION,
             OTA_SERVER_IP);

    ret = OTA_SendRequest(request, HTTP_TIMEOUT_DEF);
    if (ret != OTA_OK)
        return ret;

    if (strstr(TCPdata, "\"msg\":\"not exist\"") ||
        strstr(TCPdata, "\"code\":12012") ||
        strstr(TCPdata, "\"code\":12014"))
    {
        return OTA_ERR_NO_TASK;
    }

    if (!strstr(TCPdata, "\"msg\":\"succ\"") ||
        !strstr(TCPdata, "\"data\":{"))
    {
        printf("[OTA] Check: unexpected response\r\n");
        return OTA_ERR_PARSE;
    }

    memset(&ota_task, 0, sizeof(ota_task));

    p = strstr(TCPdata, "\"target\":\"");
    if (p)
    {
        p += 10;
        for (int i = 0; i < (int)sizeof(ota_task.target_ver) - 1 && *p && *p != '\"'; i++)
            ota_task.target_ver[i] = *p++;
    }

    p = strstr(TCPdata, "\"tid\":");
    if (p)
        ota_task.tid = strtoul(p + 6, NULL, 10);

    p = strstr(TCPdata, "\"size\":");
    if (p)
        ota_task.size = strtoul(p + 7, NULL, 10);

    p = strstr(TCPdata, "\"md5\":\"");
    if (p)
    {
        p += 7;
        for (int i = 0; i < 32 && *p && *p != '\"'; i++)
            ota_task.md5[i] = *p++;
    }

    p = strstr(TCPdata, "\"type\":");
    if (p)
        ota_task.type = (uint8_t)(p[7] - '0');

    ota_task.valid = 1;
    return OTA_OK;
}

OTA_Result OTA_ReportVersion(void)
{
    OTA_Result ret;
    ret = OTA_TCP_Connect();
    if (ret != OTA_OK)
        return ret;
    ret = OTA_DoReportVersion();

    OTA_Disconnect();
    return ret;
}

OTA_Result OTA_CheckTask(void)
{
    OTA_Result ret;
    ret = OTA_TCP_Connect();
    if (ret != OTA_OK)
        return ret;
    ret = OTA_DoCheckTask();
    OTA_Disconnect();
    return ret;
}

OTA_Result OTA_ReportAndCheck(void)
{
    OTA_Result ret;

    ret = OTA_TCP_Connect();
    if (ret != OTA_OK)
        return ret;

    ret = OTA_DoReportVersion();
    if (ret != OTA_OK)
    {

        OTA_Disconnect();
        return ret;
    }

    ret = OTA_DoCheckTask();

    OTA_Disconnect();
    return ret;
}

static void OTA_ParseVersion(const char *ver, int *v)
{
    v[0] = v[1] = v[2] = 0;
    if (!ver)
        return;

    if (*ver == 'V' || *ver == 'v')
        ver++;

    sscanf(ver, "%d.%d.%d", &v[0], &v[1], &v[2]);
}

int OTA_CompareVersion(const char *new_ver, const char *cur_ver)
{
    int vn[3], vc[3];
    OTA_ParseVersion(new_ver, vn);
    OTA_ParseVersion(cur_ver, vc);

    for (int i = 0; i < 3; i++)
    {
        if (vn[i] > vc[i])
            return 1;
        if (vn[i] < vc[i])
            return -1;
    }
    return 0;
}

static char *mem_find(const char *haystack, int haystack_len,
                      const char *needle, int needle_len)
{

    if (needle_len > haystack_len)
        return NULL;

    for (int i = 0; i <= haystack_len - needle_len; i++)
    {
        if (memcmp(haystack + i, needle, needle_len) == 0)
            return (char *)(haystack + i);
    }
    return NULL;
}

static char *http_find_body(char *buf, int buf_len)
{
    char *sep = mem_find(buf, buf_len, "\r\n\r\n", 4);
    if (sep)
        return sep + 4;
    return NULL;
}

static void OTA_EraseZone1(uint32_t total_size)
{

    uint32_t num_sectors = (total_size + FLASH_SECTOR_SIZE - 1) / FLASH_SECTOR_SIZE;
    uint32_t remain = total_size;

    printf("[OTA] Erasing Zone1: %lu sectors (~%lu KB) for %lu bytes firmware...\r\n",
           (unsigned long)num_sectors,
           (unsigned long)(num_sectors * FLASH_SECTOR_SIZE / 1024),
           (unsigned long)total_size);

    while (remain >= 65536)
    {

        uint32_t addr = total_size - remain;
        W25Q128_BlockErase_64K(addr);
        remain -= 65536;
    }

    while (remain > 0)
    {
        uint32_t addr = total_size - remain;
        W25Q128_SectorErase(addr);
        uint32_t step = (remain >= FLASH_SECTOR_SIZE) ? FLASH_SECTOR_SIZE : remain;
        remain -= step;
    }

    printf("[OTA] Erase done\r\n");

    vTaskDelay(pdMS_TO_TICKS(500));
}

static inline uint8_t hex2nibble(char c)
{
    if (c >= '0' && c <= '9')
        return (uint8_t)(c - '0');
    if (c >= 'a' && c <= 'f')
        return (uint8_t)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F')
        return (uint8_t)(c - 'A' + 10);
    return 0;
}

int OTA_VerifyFirmware(uint32_t total_size, const char *expected_md5)
{
    uint8_t digest[MD5_HASH_SIZE];
    uint8_t expected_bytes[MD5_HASH_SIZE];
    char actual_hex[33];
    MD5_CTX ctx;

    static uint8_t read_buf[4096];

    if (expected_md5 == NULL || expected_md5[0] == '\0')
        return 1;

    for (int i = 0; i < MD5_HASH_SIZE; i++)
    {
        expected_bytes[i] = (uint8_t)((hex2nibble(expected_md5[i * 2]) << 4) |
                                      hex2nibble(expected_md5[i * 2 + 1]));
    }

    MD5_Init(&ctx);
    uint32_t remain = total_size;
    uint32_t addr = 0;

    while (remain > 0)
    {

        uint32_t chunk = (remain > sizeof(read_buf)) ? (uint32_t)sizeof(read_buf) : remain;
        W25Q128_Read(addr, read_buf, chunk);
        MD5_Update(&ctx, read_buf, chunk);
        addr += chunk;
        remain -= chunk;
    }

    MD5_Final(digest, &ctx);

    if (memcmp(digest, expected_bytes, MD5_HASH_SIZE) == 0)
        return 1;

    printf("[OTA] MD5 MISMATCH!\r\n");

    return 0;
}

OTA_Result OTA_DownloadFirmware(uint16_t range_size)
{
    OTA_Result ret;
    char request[384];
    uint32_t offset = 0;
    uint32_t total_size;

    if (!ota_task.valid || ota_task.size == 0)
    {
        printf("[OTA] No valid task info, call OTA_CheckTask first\r\n");
        return OTA_ERR_DOWNLOAD;
    }

    total_size = ota_task.size;
    ota_download_progress = 0;

    if (range_size == 0)
        range_size = 3584;

    char saved_ver[24];
    Flags_ReadNewVer(saved_ver);
    uint32_t saved_offset = Flags_ReadDownloadedSize();

    int is_resume = (strcmp(saved_ver, ota_task.target_ver) == 0 && saved_offset > 0 && saved_offset < total_size);

    if (is_resume)
    {
        printf("[OTA] >>> Resume from offset %lu / %lu <<<\r\n",
               (unsigned long)saved_offset, (unsigned long)total_size);
        offset = saved_offset;

    }
    else
    {
        printf("[OTA] >>> Fresh download, erasing Zone1... <<<\r\n");
        Flags_SaveDownloadedSize(0);

        OTA_EraseZone1(total_size);
    }

    Flags_WriteNewVer(ota_task.target_ver);
    Flags_WriteFwSize(total_size);
    Flags_SaveMd5(ota_task.md5);

    printf("[OTA] Start download: %lu bytes, chunk=%u bytes (keep-alive)\r\n",
           (unsigned long)total_size, range_size);

    ret = OTA_TCP_Connect();
    if (ret != OTA_OK)
    {
        Flags_SaveDownloadedSize(offset);
        return ret;
    }

    while (offset < total_size)
    {
        int chunk_ok = 0;

        for (int retry = 0; retry < CHUNK_RETRY_MAX && !chunk_ok; retry++)
        {

            if (retry > 0)
            {
                printf("[OTA] Chunk retry %d/%d at offset %lu...\r\n",
                       retry, CHUNK_RETRY_MAX, (unsigned long)offset);

                OTA_Disconnect();

                vTaskDelay(pdMS_TO_TICKS(300));
                ret = OTA_TCP_Connect();
                if (ret != OTA_OK)
                    continue;

            }

            uint32_t range_end = offset + range_size - 1;
            if (range_end >= total_size)
                range_end = total_size - 1;

            snprintf(request, sizeof(request),
                     "GET /fuse-ota/%s/%s/%lu/download HTTP/1.1\r\n"
                     "Authorization: %s\r\n"
                     "host:%s\r\n"
                     "Connection:keep-alive\r\n"
                     "Range:bytes=%lu-%lu\r\n"
                     "\r\n",
                     OTA_PRODUCT_ID, OTA_DEVICE_NAME,
                     (unsigned long)ota_task.tid,
                     OTA_AUTHORIZATION,
                     OTA_SERVER_IP,
                     (unsigned long)offset, (unsigned long)range_end);

            ret = OTA_SendRequest(request, HTTP_TIMEOUT_DOWN);
            if (ret != OTA_OK)
                continue;

            char *body = http_find_body(TCPdata, (int)TCP_DataLength);
            if (!body)
                continue;

            int header_end = (int)(body - TCPdata);
            int chunk_bytes = (int)TCP_DataLength - header_end;

            if (chunk_bytes <= 0)
                continue;

            W25Q128_Write(offset, (uint8_t *)body, chunk_bytes);

            offset += chunk_bytes;
            Flags_SaveDownloadedSize(offset);

            ota_download_progress = (uint8_t)(offset * 100 / total_size);
            printf("[OTA] %lu / %lu  (%lu%%)\r\n",
                   (unsigned long)offset, (unsigned long)total_size,
                   (unsigned long)ota_download_progress);

            chunk_ok = 1;
        }

        if (!chunk_ok)
        {
            printf("[OTA] Chunk failed after %d retries at offset %lu\r\n",
                   CHUNK_RETRY_MAX, (unsigned long)offset);
            OTA_Disconnect();
            Flags_SaveDownloadedSize(offset);
            return OTA_ERR_DOWNLOAD;
        }

        vTaskDelay(pdMS_TO_TICKS(100));

    }

    OTA_Disconnect();

    printf("[OTA] Download done: %lu bytes\r\n", (unsigned long)offset);

    if (!OTA_VerifyFirmware(total_size, ota_task.md5))
    {
        printf("[OTA] MD5 verify FAILED, will retry on next boot\r\n");

        Flags_SaveDownloadedSize(0);
        Flags_WriteNewVer("");
        return OTA_ERR_DOWNLOAD;
    }

    Flags_SaveDownloadedSize(0);

    Flags_SetProtectFlag(PROTECT_MAGIC_NONE);

    Flags_SetUpgradeFlag(UPGRADE_MAGIC_READY);
    printf("[OTA] Upgrade flag = READY, protect = NONE, waiting for bootloader\r\n");

    return OTA_OK;
}
