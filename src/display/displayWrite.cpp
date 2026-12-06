#include "display.h"
#include "common/I2cInterface.h"
#include "board.h"

void displayDrawStart();
void displayWriteStart();

extern I2cInterface displayI2cInterface;

static Routine* const routine = &display.routine;
static const uint8_t address = SSD1306_I2C_ADDR << 1;
static I2cInterface& interface = displayI2cInterface;

static void columnAddressSetCommand();
static void setXOffsetLower();
static void setXOffsetUpper();
static void writeToRamData();
static void displayFinish();

void displayWriteStart()
{
    routineNext(routine, columnAddressSetCommand);
}

static void columnAddressSetCommand()
{
    if (interface.tryWriteTo8(address, SSD1306_REG_COMMAND, 0xB0 + display.currentPageIdx)) {
        routineNextWait(routine, setXOffsetLower, 2);
    }
}

static void setXOffsetLower()
{
    if (interface.tryWriteTo8(address, SSD1306_REG_COMMAND, 0x00 + SSD1306_X_OFFSET_LOWER)) {
        routineNextWait(routine, setXOffsetUpper, 2);
    }
}

static void setXOffsetUpper()
{
    if (interface.tryWriteTo8(address, SSD1306_REG_COMMAND, 0x10 + SSD1306_X_OFFSET_UPPER)) {
        routineNextWait(routine, writeToRamData, 2);
    }
}

static void writeToRamData()
{
    display.pageBuf[0] = SSD1306_DATA_COMMAND;

    if (interface.tryWrite(address, display.pageBuf, display.pageBufSize)) {
        routineNextWait(routine, displayFinish, 2);
    }
}

static void displayFinish()
{
    routineNextWait(routine, displayDrawStart, 200);
}
