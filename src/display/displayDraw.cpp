#include "display.h"
#include <string.h>

bool drawing = false;
uint16_t displayValue = 0;
int16_t mx = 0;
int16_t my = 0;
int16_t mz = 0;
uint16_t timeoutCounter = 0;
uint16_t errorCounter = 0;
uint16_t magsInterval = 0;
uint8_t canId = 0;
uint8_t magAddress = 0;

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

static void drawValue();
static void drawTimeout();
static void drawMx();
static void drawMy();
static void drawMz();
static void drawCanErrors();
static void drawInterval();
static void drawCanId();
static void drawMagAddress();

static uint8_t curX = 0;
static uint8_t curY = 0;

void displayDrawStart()
{
    drawing = true;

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

    routineNextWait(routine, drawValue, 2);
}

static void drawValue()
{
    char str[10] = { 0 };

    int length = format_s32(str, displayValue);
    displayDrawString(0, 0, str, length, &Font_11x18, 1);

    routineNextWait(routine, drawTimeout, 2);
}

static void drawTimeout()
{
    char str[10] = { 0 };

    int length = format_s32(str, timeoutCounter);
    displayDrawString(Font_11x18.width * 5, 0, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawCanErrors, 2);
}

static void drawCanErrors()
{
    char str[10] = { 0 };

    int length = format_s32(str, errorCounter);
    displayDrawString(Font_11x18.width * 5 + Font_7x10.width * 5 + 1, 0, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawMx, 2);
}

static void drawMx()
{
    char str[10] = { 0 };

    int length = format_s32(str, mx);
    displayDrawString(0, Font_11x18.height, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawMy, 2);
}

static void drawMy()
{
    char str[10] = { 0 };

    int length = format_s32(str, my);
    displayDrawString(Font_7x10.width * 6 + 1, Font_11x18.height, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawMz, 2);
}

static void drawMz()
{
    char str[10] = { 0 };

    int length = format_s32(str, mz);
    displayDrawString(Font_7x10.width * 2 *  6 + 1, Font_11x18.height, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawInterval, 2);
}

static void drawInterval()
{
    char str[10] = { 0 };

    int length = format_s32(str, magsInterval);
    displayDrawString(0, Font_11x18.height * 2, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawCanId, 2);
}

static void drawCanId()
{
    char str[10] = { 0 };

    int length = format_s32(str, canId);
    displayDrawString(0, Font_11x18.height * 3, str, length, &Font_7x10, 1);

    routineNextWait(routine, drawMagAddress, 2);
}

static void drawMagAddress()
{
    char str[10] = { 0 };

    int length = format_s32(str, magAddress);
    displayDrawString(Font_11x18.width * 2, Font_11x18.height * 3, str, length, &Font_7x10, 1);

    routineNextWait(routine, displayDrawFinish, 2);
}

static void displayDrawFinish()
{
    drawing = false;

    displaySetPixel(curX, curY, 1);

    routineNextWait(routine, displayWriteStart, 2);
}
