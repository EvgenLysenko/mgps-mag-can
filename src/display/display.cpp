#include "display.h"
#include "ssd1306_fonts.h"

struct Display display = { 0 };

static uint8_t pageBuf[DISPLAY_WIDTH * SSD1306_HEIGHT / SSD1306_PAGES / 8 + 1] = { 0 };

#define DISPLAY_PAGE_SIZE 8 //( ??? SSD1306_HEIGHT / SSD1306_PAGES)

void displayInitStart();
void displayWriteStart();

void displayInit()
{
    display.pageBuf = pageBuf;
    display.pageBufSize = sizeof(pageBuf);

    routineNext(&display.routine, displayInitStart);
}

inline uint8_t isInCurrentPage(uint8_t x, uint8_t y)
{
    return y >= display.currentPageIdx * DISPLAY_PAGE_SIZE && y < (display.currentPageIdx + 1) * DISPLAY_PAGE_SIZE;
}

void displaySetPixel(uint8_t x, uint8_t y, uint8_t color)
{
    if (!isInCurrentPage(x, y))
        return;

    y %= DISPLAY_PAGE_SIZE;

    uint8_t bufIdx = x;
    if (color)
        pageBuf[bufIdx + 1] |= 1 << (y % 8);
    else
        pageBuf[bufIdx + 1] &= ~(1 << (y % 8));
}

char displayDrawChar(uint8_t x, uint8_t y, char ch, const SSD1306_Font_t* font, SSD1306_COLOR color)
{
    uint32_t i, b, j;

    // Check if character is valid
    if (ch < 32 || ch > 126)
        return 0;

    // Char width is not equal to font width for proportional font
    const uint8_t char_width = font->char_width ? font->char_width[ch-32] : font->width;
    // Check remaining space on current line
    if (SSD1306_WIDTH < (x + char_width) ||
        SSD1306_HEIGHT < (y + font->height))
    {
        // Not enough space on current line
        return 0;
    }

    // Use the font to write
    for (i = 0; i < font->height; i++) {
        b = font->data[(ch - 32) * font->height + i];
        for (j = 0; j < char_width; j++) {
            if ((b << j) & 0x8000)  {
                displaySetPixel(x + j, (y + i), (SSD1306_COLOR) color);
            }
            else {
                displaySetPixel(x + j, (y + i), (SSD1306_COLOR)!color);
            }
        }
    }

    // Return written char for validation
    return ch;
}

char displayDrawString(uint8_t x, uint8_t y, const char* str, uint16_t length, const SSD1306_Font_t* font, SSD1306_COLOR color)
{
    for (int i = 0; i < length; ++i) {
        if (displayDrawChar(x + font->width * i, y, str[i], font, color) != str[i]) {
            // Char could not be written
            return str[i];
        }
    }

    // Everything ok
    return 0;
}
