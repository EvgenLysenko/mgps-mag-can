#include "display.h"
#include "common/I2cInterface.h"
#include "board.h"

#include "common/I2cInterface.h"

void displayReadStart();
static Routine* routine = &display.routine;

#define TX_SIZE (DISPLAY_WIDTH * SSD1306_HEIGHT / 8 / 8 + 1)
#define RX_SIZE 10

static unsigned char magsRxBuf[RX_SIZE] = { 0 };
static unsigned char magsTxBuf[TX_SIZE] = { 0 };

I2cInterface displayI2cInterface(&DISPLAY_HI2C, I2cInterface::I2C_MODE_DMA, magsTxBuf, TX_SIZE, magsRxBuf, RX_SIZE);
static I2cInterface& interface = displayI2cInterface;

void displayWriteStart();
void displayDrawStart();

static const uint8_t address = SSD1306_I2C_ADDR << 1;

static void initCommandsStart();
static void commandListSendCommand();
static void initFinished();

static const uint8_t commands[] = {
    // 00 reset
    0xAE, // Display off
    0x20, //Set Memory Addressing Mode
    0x00, // 00b,Horizontal Addressing Mode; 01b,Vertical Addressing Mode;
          // 10b,Page Addressing Mode (RESET); 11b,Invalid
    0xB0, //Set Page Start Address for Page Addressing Mode,0-7

#ifdef SSD1306_MIRROR_VERT
    0xC0, // Mirror vertically
#else
    0xC8, //Set COM Output Scan Direction
#endif

    0x00, //---set low column address
    0x10, //---set high column address

    0x40, //--set start line address - CHECK

    0x81, // kSetContrastControlRegister
    0xFF, // contrast

#ifdef SSD1306_MIRROR_HORIZ
    0xA0, // Mirror horizontally
#else
    0xA1, //--set segment re-map 0 to 127 - CHECK
#endif

#ifdef SSD1306_INVERSE_COLOR
    0xA7, //--set inverse color
#else
    0xA6, //--set normal color
#endif

// Set multiplex ratio.
#if (SSD1306_HEIGHT == 128)
    // Found in the Luma Python lib for SH1106.
    0xFF,
#else
    0xA8, //--set multiplex ratio(1 to 64) - CHECK
#endif

#if (SSD1306_HEIGHT == 32)
    0x1F, //
#elif (SSD1306_HEIGHT == 64)
    0x3F, //
#elif (SSD1306_HEIGHT == 128)
    0x3F, // Seems to work for 128px high displays too.
#else
#error "Only 32, 64, or 128 lines of height are supported!"
#endif

    0xA4, //0xa4,Output follows RAM content;0xa5,Output ignores RAM content

    0xD3, //-set display offset - CHECK
    0x00, //-not offset

    0xD5, //--set display clock divide ratio/oscillator frequency
    0xF0, //--set divide ratio

    0xD9, //--set pre-charge period
    0x22, //

    0xDA, //--set com pins hardware configuration - CHECK
#if (SSD1306_HEIGHT == 32)
    0x02,
#elif (SSD1306_HEIGHT == 64)
    0x12,
#elif (SSD1306_HEIGHT == 128)
    0x12,
#else
#error "Only 32, 64, or 128 lines of height are supported!"
#endif

    0xDB, //--set vcomh
    0x20, //0x20,0.77xVcc

    0x8D, //--set DC-DC enable
    0x14, //

    //ssd1306_SetDisplayOn(1); //--turn on SSD1306 panel
    0xAF,   // Display on
};

void displayInitStart()
{
    routineNextWait(routine, initCommandsStart, 100);
}

static void initCommandsStart()
{
    display.commandIdx = 0;

    routineNext(routine, commandListSendCommand);
}

static void commandListSendCommand()
{
    if (interface.tryWriteTo8(address, SSD1306_REG_COMMAND, commands[display.commandIdx])) {
        ++display.commandIdx;

        if (display.commandIdx >= sizeof(commands) / sizeof(commands[0]))
            routineNext(routine, initFinished);
    }
}

static void initFinished()
{
    display.currentPageIdx = -1;

    routineNext(routine, displayDrawStart);
}
