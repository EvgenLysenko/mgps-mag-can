#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include <stdint.h>
#include "common/routine.h"
#include "ssd1306_fonts.h"

#ifndef SSD1306_HEIGHT
#define SSD1306_HEIGHT          64
#endif

// SSD1306 width in pixels
#ifndef SSD1306_WIDTH
#define SSD1306_WIDTH           128
#endif

#ifndef SSD1306_PAGES
#define SSD1306_PAGES           8
#endif

#define DISPLAY_WIDTH           SSD1306_WIDTH
#define DISPLAY_HEIGHT          SSD1306_HEIGHT
#define DISPLAY_PAGES           SSD1306_PAGES

#define SSD1306_I2C_ADDR        0x3C

#define SSD1306_REG_COMMAND     0x00
#define SSD1306_DATA_COMMAND    0x40

#ifdef SSD1306_X_OFFSET
#define SSD1306_X_OFFSET_LOWER (SSD1306_X_OFFSET & 0x0F)
#define SSD1306_X_OFFSET_UPPER ((SSD1306_X_OFFSET >> 4) & 0x07)
#else
#define SSD1306_X_OFFSET_LOWER 0
#define SSD1306_X_OFFSET_UPPER 0
#endif

#define SSD1306_COLOR uint8_t

void displayInit();

struct Display
{
    Routine routine;
    union {
        uint8_t commandIdx;
        uint8_t currentPageIdx;
    };

    uint8_t* pageBuf;
    uint8_t pageBufSize;
};

extern struct Display display;

void displaySetPixel(uint8_t x, uint8_t y, uint8_t color);
char displayDrawChar(uint8_t x, uint8_t y, char ch, const SSD1306_Font_t* font, SSD1306_COLOR color);
char displayDrawString(uint8_t x, uint8_t y, const char* str, uint16_t length, const SSD1306_Font_t* font, SSD1306_COLOR color);

#endif//__DISPLAY_H__
