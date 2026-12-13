#include "display.h"
#include <string.h>

uint16_t displayValue;
int16_t mx = 0;
int16_t my = 0;
int16_t mz = 0;

typedef unsigned char u8;
typedef short s16;
typedef long s32;
typedef unsigned long u32;

int format_s16_dot(char* buf, short value, int dot);

int format_s32(char* buf, s32 value_)
{//4294967296   10
    if(!value_) {
        *buf = '0';
        return 1;
    }

    char c = 0;
    int n = 0;
    u32 value = value_;
    if(value_<0) {
        *buf++ = '-';
        ++n;
        value = -value_;
    }

    for(u32 i=1e9; i>0; i/=10){
        u8 digit=value/i;
        if(digit) c='0';
        if(c) {
            *buf++ = c+digit;
            ++n;
        }
        value-=digit*i;
    }

    return n;
}

int format_s16_dot(char* buf, s16 value, int dot)
{
    int n = format_s32(buf, value);
    if(n >= dot && dot > 0) {
        for(int i = 0; i < dot; ++i)
        {
            buf[n - i] = buf[n - i - 1];
        }

        buf[n - dot] = '.';
        ++n;
    }

    return n;
}


void displayDrawStart();
void displayWriteStart();

static Routine* const routine = &display.routine;

static void displayDrawPage();
static void displayDrawFinish();

static void drawWeight();
static void drawBattaryVoltage();

static uint8_t curX = 0;
static uint8_t curY = 0;

void displayDrawStart()
{
    routineNext(routine, displayDrawPage);
}

static void displayDrawPage()
{
    ++display.currentPageIdx;

    // last page drawn
    if (display.currentPageIdx >= SSD1306_HEIGHT / SSD1306_PAGES) {
        display.currentPageIdx = 0;

        ++curX;
        if (curX >= DISPLAY_WIDTH) {
            curX = 0;
            ++curY;

            if (curY >= SSD1306_HEIGHT) {
                curY = 0;
            }
        }
    }

    for (int i = 1; i < display.pageBufSize; ++i) {
        memset(display.pageBuf + 1, 0, display.pageBufSize - 1);
        //display.pageBuf[i] = 0;
    }

    routineNextWait(routine, drawWeight, 2);
}

static void drawWeight()
{
    //displayDrawString(20, 2, "mgps", 4, &Font_16x26, 1);

    routineNextWait(routine, drawBattaryVoltage, 2);
}

static void drawMz()
{
    char str[10] = { 0 };

    int length = format_s32(str, mz);
    displayDrawString(Font_7x10.width * 2 *  4 + 1, Font_11x18.height, str, length, &Font_7x10, 1);

    displaySetPixel(curX, curY, 1);

    routineNextWait(routine, displayDrawFinish, 2);
}

static void drawMy()
{
    char str[10] = { 0 };

    int length = format_s32(str, my);
    displayDrawString(Font_7x10.width * 4 + 1, Font_11x18.height, str, length, &Font_7x10, 1);

    displaySetPixel(curX, curY, 1);

    routineNextWait(routine, drawMz, 2);
}

static void drawMx()
{
    char str[10] = { 0 };

    int length = format_s32(str, mx);
    displayDrawString(0, Font_11x18.height, str, length, &Font_7x10, 1);

    displaySetPixel(curX, curY, 1);

    routineNextWait(routine, drawMy, 2);
}

static void drawBattaryVoltage()
{
    char str[10] = { 0 };

    int length = format_s32(str, displayValue);
    displayDrawString(5, 0, str, length, &Font_11x18, 1);

    displaySetPixel(curX, curY, 1);

    routineNextWait(routine, drawMx, 2);
}

static void displayDrawFinish()
{
    routineNextWait(routine, displayWriteStart, 2);
}
