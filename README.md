# 基于 STM32 多节点 CAN 与双区回滚 OTA 的汽车数字仪表盘

基于 **STM32F407ZGT6（主控）+ 2× STM32F103C8T6（从节点）** 构建的分布式汽车数字仪表盘与远程安全 OTA 升级系统。系统由 `Boot`、`APP`、`F1_1`、`F1_2` 四个独立 Keil MDK 工程组成，实现了 **500kbps 异构多节点 CAN 通信**、**FreeRTOS + LVGL 8.3 仪表渲染**、**ESP8266 裸 HTTP/1.1 断点续传下载** 以及 **W25Q128 外置双分区 IAP BootLoader 自动回滚**。

---

## 一、系统总体架构

```mermaid
flowchart LR
    subgraph Slaves["CAN 从节点 (STM32F103C8T6, 72MHz, APB1=36MHz)"]
        F1_1["F1_1: 车身数据采集节点<br/>USART1 解析输入 → 100ms 周期发 CAN 0x200<br/>(车速 / 转速 / 油量 / 水温)"]
        F1_2["F1_2: 按键与警示灯节点<br/>4路按键 4状态消抖FSM → 事件发 CAN 0x201<br/>(安全带/车门/故障/刹车位掩码)"]
    end

    subgraph Master["主控节点 (STM32F407ZGT6, 168MHz, APB1=42MHz)"]
        CAN["CAN1 500kbps (FIFO0)"]
        RTOS["FreeRTOS V10.3.1 (6 Tasks)<br/>LVGL / Lv_show / CAN / espRx / OTA / IWDG"]
        LCD["ILI9341 320×240 (SPI3) + XPT2046 触摸"]
        W25["W25Q128 16MB (SPI1 21MHz)<br/>Zone1(6M) 下载 | Zone2(6M) 备份 | Zone3(4KB) 标志"]
        ESP["ESP8266 (USART6 DMA+IDLE)<br/>AT 裸 HTTP/1.1 Range 3.5KB 断点续传"]
    end

    F1_1 & F1_2 -->|500kbps CAN 总线| CAN
    CAN --> RTOS
    RTOS --> LCD
    RTOS <--> W25
    RTOS <--> ESP
```

---

## 二、四个子工程说明

| 子工程目录 | MCU 型号 | 主频 | 系统/中间件 | 核心职责 |
|---|---|---|---|---|
| `Boot/` | STM32F407ZGT6 | 168 MHz | 裸机 + HAL | 独立 IAP BootLoader（~15.5KB）：校验标志与栈顶、搬运 Zone1→APP、3 次失败回滚 Zone2→APP、安全跳转 |
| `APP/` | STM32F407ZGT6 | 168 MHz | FreeRTOS + LVGL 8.3 | 仪表盘主控：CAN 接收解析、LVGL UI 渲染、ESP8266 断点续传 OTA 下载与 MD5 校验、看门狗喂狗 |
| `F1_1/` | STM32F103C8T6 | 72 MHz | FreeRTOS | 车身数据从节点：USART1 接收 `"speed,rpm,fuel,temp\n"` 并每 100ms 打包发送 CAN 帧 `0x200` |
| `F1_2/` | STM32F103C8T6 | 72 MHz | FreeRTOS | 警示灯按键从节点：1ms 扫描 4 路按键 4 状态消抖 FSM（20ms 消抖），变化时发送 CAN 帧 `0x201` |

---

## 三、核心技术细节

### 1. 内外双层 Flash 分区与 3 状态回滚机
- **STM32F407 片内 Flash（1MB）**：
  - `0x08000000 ~ 0x0800FFFF`（预留 64KB，Boot 链接 48KB）：**BootLoader**
  - `0x08010000 ~ 0x080FFFFF`（960KB，Sector 4~11）：**APP**（入口完成 `SCB->VTOR = 0x08010000` + 内存屏障后开启全局中断）
- **W25Q128 片外 Flash（16MB）**：
  - **Zone1**（`0x000000 ~ 0x5FFFFF`，6MB）：OTA 固件下载暂存区
  - **Zone2**（`0x600000 ~ 0xBFFFFF`，6MB）：已验证历史固件备份区
  - **Zone3**（`0xC00000`，4KB）：升级标志、版本号、固件大小、断点偏移、`boot_fail_cnt`、MD5 元数据（R-M-E-W 管理）
- **防变砖状态机**：采用按位取反魔数 `READY (0xAA55AA55)` → `COMMITTED (0x55AA55AA)` → `PROTECT_OK (0xBB66BB66)`；Boot 擦写扇区及每写入 4KB 均周期喂狗并执行首 1KB 回读校验；新固件启动连续失败 3 次（`boot_fail_cnt >= 3`）自动从 Zone2 回滚。

### 2. ESP8266 串口 DMA + 裸 HTTP/1.1 断点续传 OTA
- USART6（`PC6/PC7`）采用 `HAL_UARTEx_ReceiveToIdle_DMA()` 不定长接收并解析 `+IPD` 帧；
- 单条 Keep-Alive TCP 连接复用，按 **3584 字节（3.5KB）** 发起 HTTP `Range` 分片下载（适配 4096B 缓冲区且对齐 W25Q128 256B 页边界），支持单片 10 次重试；
- 使用二进制安全的 `mem_find()` 查找 `\r\n\r\n` 防止 `.bin` 内 `0x00` 截断；
- 持久化 `downloaded_size` 支持同版本免擦除断点续传，下载完毕后从 W25Q128 全量回读计算 **MD5** 校验；
- 通过挂起 `espRx` 任务与三步 AT 状态清理（`+++` 退透传 → `AT+MQTTCLEAN=0` → 关闭 TCP/单连接）仲裁串口资源。

### 3. 异构多节点 500kbps CAN 总线通信
- **位时序精确对齐**：
  - STM32F407（APB1=42MHz）：`PSC=6, BS1=9TQ, BS2=4TQ, SJW=1TQ` → `14TQ = 500kbps`（采样点 71.4%）；
  - STM32F103（APB1=36MHz）：`PSC=6, BS1=8TQ, BS2=3TQ, SJW=1TQ` → `12TQ = 500kbps`（采样点 75.0%）。
- **协议帧定义（标准 11 位 ID，小端序）**：
  - `0x200`（DLC=8，高优先级，100ms 周期）：`Byte[0..1]=speed`，`Byte[2..3]=rpm`，`Byte[4]=fuel`，`Byte[5]=temp`；
  - `0x201`（DLC=1，事件驱动）：`Byte[0]` 位掩码（`bit0` 安全带、`bit1` 车门、`bit2` 故障灯、`bit3` 刹车）。
- 从节点关闭 `AutoRetransmission` 避免总线异常卡死发送邮箱，主控开启 `AutoBusOff` 并做初始化降级容错。

### 4. FreeRTOS 任务划分（`APP/`）
| 任务 | 优先级 | 栈大小 | 职责 |
|---|---|---|---|
| `LVGLTask` | AboveNormal | 8 KB | 等待 `LVGL_READY` 后周期运行 `lv_timer_handler()` |
| `Lv_page_show` | Normal | 4 KB | 初始化 LCD、触摸、W25Q128 与 LVGL 界面并释放 `LVGL_READY` |
| `CANHandle` | Normal | 1 KB | 初始化 CAN1 并每 5ms 轮询 FIFO0 更新车辆状态 |
| `espRx` | BelowNormal | 2 KB | ESP8266 复位、连 Wi-Fi、初始化 MQTT 并释放 `OTA_READY` |
| `OTA` | Low | 4 KB | 响应非阻塞升级按钮请求、10s 周期版本检查、分片下载与校验 |
| `IWDG` | Low | 1 KB | 每 2s 周期喂狗（超时 5s），OTA 复位阶段配合停喂触发复位 |

---

## 四、编译与配置说明

1. **工具链**：Keil MDK-ARM（ARMCC v5）+ STM32CubeMX。
2. **填入个人配置**：
   - Wi-Fi 与 MQTT 占位符：`APP/MID/ESP_MQTT.h`（`USER_SSID`、`USER_PASS`、`MQTT_PRODUCT_ID`、`MQTT_DEVICE_NAME`、`MQTT_AUTH_PARAM`）；
   - OneNET OTA 占位符：`APP/MID/ota_http.h`（`OTA_PRODUCT_ID`、`OTA_DEVICE_NAME`、`OTA_USER_ID`、`OTA_AUTH_TOKEN`）。
3. **烧录顺序**：
   - 先编译并烧录 `Boot/MDK-ARM/Boot.uvprojx` 至 `0x08000000`；
   - 再编译并烧录 `APP/MDK-ARM/THE_CarUser.uvprojx` 至 `0x08010000`；
   - 分别烧录 `F1_1`、`F1_2` 至两块 STM32F103C8T6 从节点并接入 500kbps CAN 总线（两端接 120Ω 终端电阻）。
