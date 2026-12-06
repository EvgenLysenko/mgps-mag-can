#include "board.h"
#include "mags/mags.h"
#include "display/display.h"

const char appName[] = "mag-can";
const char appVersionStr[] = "0.0.1";
const uint16_t appVersionStrLength = sizeof(appVersionStr) - 1;

uint32_t timerTick = 0;
uint16_t counter = 0;

extern "C" {
void onTimerTick();
void appTimer();
void appInit();
void appLoop();
uint32_t getTime();
}

uint32_t getTime()
{
    return timerTick;
}

uint16_t fpsCounter = 0;

void onTimerTick()
{
    ++timerTick;

    if (++fpsCounter == 1000) {
        fpsCounter = 0;

        magsManager.fps = magsManager.counter;
        magsManager.counter = 0;
    }

    appTimer();

    ++counter;
}

void appTimer()
{
    routineTick(&magsManager);
    routineTick(&display.routine);
}

void appInit()
{
    on(LED);
    magsManager.init();
    displayInit();
}

void appLoop()
{
    if (counter >= 1000) {
        off(LED);
        counter = 0;
    }
    else if (counter >= 900) {
        on(LED);
    }

    magsManager.loop();
    routineRun(&display.routine);
}
