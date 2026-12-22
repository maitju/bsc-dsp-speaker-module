/*
 * lcd.h
 *
 *  Created on: 28 Jan 2026
 *      Author: maitj
 */
#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "fonts.h"
#include "main.h"
#include "spi.h"
#include <stdint.h>
#include <string.h>
#define USE_DMA 1
#define LCD_SPI_PORT hspi1
extern SPI_HandleTypeDef LCD_SPI_PORT;
#define LCD_RST_PORT LCD_RES_GPIO_Port
#define LCD_RST_PIN LCD_RES_Pin
#define LCD_DC_PORT LCD_DC_GPIO_Port
#define LCD_DC_PIN LCD_DC_Pin
#define LCD_CS_PORT LCD_CS_GPIO_Port
#define LCD_CS_PIN LCD_CS_Pin
#define LCD_WIDTH 240
#define LCD_HEIGHT 320
#define X_SHIFT 0
#define Y_SHIFT 0
#define ABS(x)   ((x) > 0 ? (x) : -(x))
#define WHITE       0xFFFF
#define BLACK       0x0000
#define BLUE        0x001F
#define RED         0xF800
#define MAGENTA     0xF81F
#define GREEN       0x07E0
#define CYAN        0x7FFF
#define YELLOW      0xFFE0
#define GRAY        0X8430
#define BRED        0XF81F
#define GRED        0XFFE0
#define GBLUE       0X07FF
#define BROWN       0XBC40
#define BRRED       0XFC07
#define DARKBLUE    0X01CF
#define LIGHTBLUE   0X7D7C
#define GRAYBLUE    0X5458

#define LIGHTGREEN  0X841F
#define LGRAY       0XC618
#define LGRAYBLUE   0XA651
#define LBBLUE      0X2B12

#define LCD_NOP     0x00
#define LCD__SWRESET 0x01
#define LCD__RDDID   0x04
#define LCD_RDDST   0x09

#define LCD_SLPIN   0x10
#define LCD_SLPOUT  0x11
#define LCD_PTLON   0x12
#define LCD_NORON   0x13

#define LCD_INVOFF  0x20
#define LCD_INVON   0x21
#define LCD_DISPOFF 0x28
#define LCD_DISPON  0x29
#define LCD_CASET   0x2A
#define LCD_RASET   0x2B
#define LCD_RAMWR   0x2C
#define LCD_RAMRD   0x2E

#define LCD_PTLAR   0x30
#define LCD_COLMOD  0x3A
#define LCD_MADCTL  0x36

/* RGB/BGR Order ('0' = RGB, '1' = BGR) */
#define LCD_MADCTL_RGB 0x88

#define LCD_RDID1   0xDA
#define LCD_RDID2   0xDB
#define LCD_RDID3   0xDC
#define LCD_RDID4   0xDD

/* Basic operations */
#define LCD_RST_Clr() HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_RESET)
#define LCD_RST_Set() HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_SET)

#define LCD_DC_Clr() HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET)
#define LCD_DC_Set() HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET)
#define LCD_Select() HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET)
#define LCD_UnSelect() HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET)

/* Advanced options */
#define LCD_COLOR_MODE_16bit 0x55    //  RGB565 (16bit)
#define LCD_COLOR_MODE_18bit 0x66    //  RGB666 (18bit)

//Prototypes
void LCD_Fill_Color(uint16_t color);
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void LCD_Fill(uint16_t xSta, uint16_t ySta, uint16_t xEnd, uint16_t yEnd, uint16_t color);
void LCD_DrawPixel_4px(uint16_t x, uint16_t y, uint16_t color);
void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawRectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_DrawCircle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color);
void LCD_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data);
void LCD_InvertColors(uint8_t invert);
void LCD_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color);
void LCD_DrawFilledTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color);
void LCD_DrawFilledCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);

void LCD_Init(void);
void LCD_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor);
void LCD_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor);
#endif /* INC_LCD_H_ */
