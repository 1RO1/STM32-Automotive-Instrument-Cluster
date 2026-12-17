#include "ili9341.h"
#include "spi.h"
#include "dma.h"

_lcd_dev lcddev;

void LCD_SendCmd(uint8_t cmd)
{
    LCD_DC_Clr();
    LCD_CS_Clr();

    HAL_SPI_Transmit(&hspi3, &cmd, 1, HAL_MAX_DELAY);
    LCD_CS_Set();
}

void LCD_SendData(uint8_t data)
{
    LCD_DC_Set();
    LCD_CS_Clr();
    HAL_SPI_Transmit(&hspi3, &data, 1, HAL_MAX_DELAY);
    LCD_CS_Set();
}

void LCD_WriteReg(uint8_t reg, uint16_t data)
{
    LCD_SendCmd(reg);
    LCD_SendData(data);
}

void LCD_WriteRAM_Prepare(void)
{
    LCD_SendCmd(lcddev.wramcmd);
}

void LCD_WriteData_16Bit(uint16_t data)
{
    LCD_DC_Set();
    LCD_CS_Clr();

    HAL_SPI_Transmit(&hspi3, (uint8_t *)&data + 1, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi3, (uint8_t *)&data, 1, HAL_MAX_DELAY);
    LCD_CS_Set();
}

void lcd_write_16bit_data_array(const uint16_t *data, uint32_t len)
{
    uint16_t i;
    LCD_CS_Clr();
    LCD_DC_Set();
    for (i = 0; i < len; i++)
    {
        uint8_t high_byte = data[i] >> 8;
        uint8_t low_byte = data[i] & 0xFF;

        HAL_SPI_Transmit(&hspi3, &high_byte, 1, HAL_MAX_DELAY);
        HAL_SPI_Transmit(&hspi3, &low_byte, 1, HAL_MAX_DELAY);
    }
    LCD_CS_Set();
}

void LCD_RESET(void)
{
    LCD_RST_Clr();
    delay_ms(50);
    LCD_RST_Set();
    delay_ms(50);
}

void LCD_BackLight_On(void)
{
    HAL_GPIO_WritePin(LCD_LED_GPIO_Port, LCD_LED_Pin, GPIO_PIN_SET);
}

void LCD_BackLight_Off(void)
{
    HAL_GPIO_WritePin(LCD_LED_GPIO_Port, LCD_LED_Pin, GPIO_PIN_RESET);
}

void LCD_SetWindow(uint16_t startX, uint16_t startY, uint16_t endX, uint16_t endY)
{

    LCD_SendCmd(0x2A);
    LCD_SendData(startX >> 8);
    LCD_SendData(startX & 0xFF);
    LCD_SendData(endX >> 8);
    LCD_SendData(endX & 0xFF);

    LCD_SendCmd(0x2B);
    LCD_SendData(startY >> 8);
    LCD_SendData(startY & 0xFF);
    LCD_SendData(endY >> 8);
    LCD_SendData(endY & 0xFF);

    LCD_SendCmd(0x2C);

}

void LCD_SetCursor(uint16_t x, uint16_t y)
{
    LCD_SetWindow(x, y, x, y);
}

void LCD_Clear(uint16_t color)
{
    uint32_t total_pixels = lcddev.width * lcddev.height;

    uint8_t color_high = color >> 8;
    uint8_t color_low = color & 0xFF;

    LCD_SetWindow(0, 0, lcddev.width, lcddev.height);

    LCD_DC_Set();
    LCD_CS_Clr();
    for (uint32_t i = 0; i < total_pixels; i++)
    {

        HAL_SPI_Transmit(&hspi3, &color_high, 1, HAL_MAX_DELAY);
        HAL_SPI_Transmit(&hspi3, &color_low, 1, HAL_MAX_DELAY);
    }
    LCD_CS_Set();
}

void LCD_SetDirection(uint8_t direction)
{

    lcddev.setxcmd = 0x2A;
    lcddev.setycmd = 0x2B;
    lcddev.wramcmd = 0x2C;
    switch (direction)
    {
    case 0:
        lcddev.width = LCD_WIDTH;
        lcddev.height = LCD_HEIGHT;

        LCD_SendCmd(0x36);
        LCD_SendData((1 << 3) | (0 << 6) | (0 << 7));
        break;
    case 1:

        lcddev.width = LCD_HEIGHT;
        lcddev.height = LCD_WIDTH;

        LCD_SendCmd(0x36);
        LCD_SendData((1 << 3) | (0 << 7) | (1 << 6) | (1 << 5));
        break;
    case 2:
        lcddev.width = LCD_WIDTH;
        lcddev.height = LCD_HEIGHT;

        LCD_SendCmd(0x36);
        LCD_SendData((1 << 3) | (1 << 6) | (1 << 7));
        break;
    case 3:
        lcddev.width = LCD_HEIGHT;
        lcddev.height = LCD_WIDTH;

        LCD_SendCmd(0x36);
        LCD_SendData((1 << 3) | (1 << 7) | (1 << 5));
        break;
    default:

        break;
    }
}

void LCD_Init(void)
{

    LCD_RESET();

    delay_ms(100);

    LCD_SendCmd(0xCF);
    LCD_SendData(0x00);
    LCD_SendData(0xD9);
    LCD_SendData(0X30);
    LCD_SendCmd(0xED);
    LCD_SendData(0x64);
    LCD_SendData(0x03);
    LCD_SendData(0X12);
    LCD_SendData(0X81);
    LCD_SendCmd(0xE8);
    LCD_SendData(0x85);
    LCD_SendData(0x10);
    LCD_SendData(0x7A);
    LCD_SendCmd(0xCB);
    LCD_SendData(0x39);
    LCD_SendData(0x2C);
    LCD_SendData(0x00);
    LCD_SendData(0x34);
    LCD_SendData(0x02);
    LCD_SendCmd(0xF7);
    LCD_SendData(0x20);
    LCD_SendCmd(0xEA);
    LCD_SendData(0x00);
    LCD_SendData(0x00);

    LCD_SendCmd(0xC0);
    LCD_SendData(0x1B);
    LCD_SendCmd(0xC1);
    LCD_SendData(0x12);

    LCD_SendCmd(0xC5);
    LCD_SendData(0x08);
    LCD_SendData(0x26);
    LCD_SendCmd(0xC7);
    LCD_SendData(0XB7);

    LCD_SendCmd(0x36);
    LCD_SendData(0x08);

    LCD_SendCmd(0x3A);
    LCD_SendData(0x55);

    LCD_SendCmd(0xB1);
    LCD_SendData(0x00);
    LCD_SendData(0x1A);

    LCD_SendCmd(0xB6);
    LCD_SendData(0x0A);
    LCD_SendData(0xA2);

    LCD_SendCmd(0xF2);
    LCD_SendData(0x00);
    LCD_SendCmd(0x26);
    LCD_SendData(0x01);

    LCD_SendCmd(0xE0);
    LCD_SendData(0x0F);
    LCD_SendData(0x1D);
    LCD_SendData(0x1A);
    LCD_SendData(0x0A);
    LCD_SendData(0x0D);
    LCD_SendData(0x07);
    LCD_SendData(0x49);
    LCD_SendData(0x66);
    LCD_SendData(0x3B);
    LCD_SendData(0x07);
    LCD_SendData(0x11);
    LCD_SendData(0x01);
    LCD_SendData(0x09);
    LCD_SendData(0x05);
    LCD_SendData(0x04);

    LCD_SendCmd(0XE1);
    LCD_SendData(0x00);
    LCD_SendData(0x18);
    LCD_SendData(0x1D);
    LCD_SendData(0x02);
    LCD_SendData(0x0F);
    LCD_SendData(0x04);
    LCD_SendData(0x36);
    LCD_SendData(0x13);
    LCD_SendData(0x4C);
    LCD_SendData(0x07);
    LCD_SendData(0x13);
    LCD_SendData(0x0F);
    LCD_SendData(0x2E);
    LCD_SendData(0x2F);
    LCD_SendData(0x05);

    LCD_SendCmd(0x2B);
    LCD_SendData(0x00);
    LCD_SendData(0x00);
    LCD_SendData(0x01);
    LCD_SendData(0x3F);
    LCD_SendCmd(0x2A);
    LCD_SendData(0x00);
    LCD_SendData(0x00);
    LCD_SendData(0x00);
    LCD_SendData(0xEF);

    LCD_SendCmd(0x11);

    HAL_Delay(120);

    LCD_SendCmd(0x29);

    LCD_SetDirection(USE_HORIZONTAL);

    LCD_BackLight_On();

    LCD_Clear(WHITE);
}

#define LCD_BUF_SIZE 8192

extern DMA_HandleTypeDef hdma_spi3_tx;

static uint8_t lcd_buf[LCD_BUF_SIZE] __attribute__((aligned(4)));

void LCD_FillBlock(uint16_t xsta, uint16_t ysta, uint16_t xend, uint16_t yend, uint16_t *color)
{
#if USE_DMA_FillBlock

    uint16_t height, width;
    uint32_t byte_sum;
    width = xend - xsta + 1;

    height = yend - ysta + 1;
    byte_sum = width * height * 2;

    LCD_SetWindow(xsta, ysta, xend, yend);
    LCD_DC_Set();
    LCD_CS_Clr();

    while (byte_sum > 0)
    {
        uint32_t bytes_to_send = (byte_sum > LCD_BUF_SIZE) ? LCD_BUF_SIZE : byte_sum;

        for (uint32_t i = 0; i < bytes_to_send; i += 2)
        {
            uint8_t high_byte = *color >> 8;
            uint8_t low_byte = *color & 0xFF;
            lcd_buf[i] = high_byte;
            lcd_buf[i + 1] = low_byte;
            color++;

        }

        while (HAL_SPI_GetState(&hspi3) != HAL_SPI_STATE_READY)
            ;

        if (HAL_SPI_Transmit_DMA(&hspi3, lcd_buf, bytes_to_send) != HAL_OK)
        {

            while (HAL_SPI_GetState(&hspi3) != HAL_SPI_STATE_READY)
                ;
            HAL_SPI_Transmit(&hspi3, lcd_buf, bytes_to_send, HAL_MAX_DELAY);
        }

        while (HAL_SPI_GetState(&hspi3) != HAL_SPI_STATE_READY)
            ;
        while (__HAL_SPI_GET_FLAG(&hspi3, SPI_FLAG_BSY) != RESET)
            ;

        byte_sum -= bytes_to_send;
    }
    LCD_CS_Set();
#else

    uint16_t width = xend - xsta + 1;
    uint16_t height = yend - ysta + 1;

    LCD_SetWindow(xsta, ysta, xend, yend);

    LCD_DC_Set();
    LCD_CS_Clr();

    for (uint32_t i = 0; i < (uint32_t)width * height; i++)
    {

        uint8_t high_byte = *color >> 8;
        uint8_t low_byte = *color & 0xFF;
        HAL_SPI_Transmit(&hspi3, &high_byte, 1, HAL_MAX_DELAY);
        HAL_SPI_Transmit(&hspi3, &low_byte, 1, HAL_MAX_DELAY);
        color++;
    }
    LCD_CS_Set();
#endif
}

void LCD_DrawPoint(uint16_t startX, uint16_t startY, uint16_t color)
{

    LCD_SetWindow(startX, startY, startX, startY);
    LCD_WriteData_16Bit(color);
}

void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t t;
    int xerr = 0, yerr = 0, delta_x, delta_y, distance;

    int incx, incy, uRow, uCol;

    delta_x = x2 - x1;

    delta_y = y2 - y1;
    uRow = x1;
    uCol = y1;

    if (delta_x > 0)
        incx = 1;
    else if (delta_x == 0)
        incx = 0;
    else
    {
        incx = -1;
        delta_x = -delta_x;
    }

    if (delta_y > 0)
        incy = 1;
    else if (delta_y == 0)
        incy = 0;
    else
    {
        incy = -1;
        delta_y = -delta_y;
    }

    if (delta_x > delta_y)
        distance = delta_x;
    else
        distance = delta_y;

    for (t = 0; t <= distance + 1; t++)
    {
        LCD_DrawPoint(uRow, uCol, color);
        xerr += delta_x;
        yerr += delta_y;

        if (xerr > distance)
        {
            xerr -= distance;
            uRow += incx;
        }
        if (yerr > distance)
        {
            yerr -= distance;
            uCol += incy;
        }
    }
}

void LCD_DrawFilledCircle(uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t color)
{
    int16_t x = 0;
    int16_t y = radius;
    int16_t d = 1 - radius;
    int16_t deltaE = 3;

    int16_t deltaSE = -2 * radius + 5;

    LCD_DrawLine(centerX - radius, centerY, centerX + radius, centerY, color);

    while (y > x)
    {
        if (d < 0)
        {

            d += deltaE;
            deltaE += 2;
            deltaSE += 2;
        }
        else
        {

            d += deltaSE;
            deltaE += 2;
            deltaSE += 4;
            y--;
        }
        x++;

        LCD_DrawLine(centerX - x, centerY + y, centerX + x, centerY + y, color);
        LCD_DrawLine(centerX - x, centerY - y, centerX + x, centerY - y, color);
        LCD_DrawLine(centerX - y, centerY + x, centerX + y, centerY + x, color);
        LCD_DrawLine(centerX - y, centerY - x, centerX + y, centerY - x, color);
    }
}
