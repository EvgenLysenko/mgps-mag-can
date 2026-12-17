#include "board.h"
#include "mags/mags.h"
#include "display/display.h"

void canTimer();
void canInit();
void canLoop();

#ifdef MGPS_CAN_MASTER
extern uint16_t displayValue;
uint16_t canDataCounter = 0;
uint16_t canDataFps = 0;
#endif

const char appName[] = "mag-can";
const char appVersionStr[] = "0.0.1";
const uint16_t appVersionStrLength = sizeof(appVersionStr) - 1;

uint32_t timerTick = 0;
static uint16_t counter = 0;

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

#ifdef MGPS_CAN_MASTER
        canDataFps = canDataCounter;
        canDataCounter = 0;
        displayValue = canDataFps;
#endif
    }

    appTimer();

    ++counter;
}

void Request_Slave_Data(uint32_t slave_id);

void appTimer()
{
    routineTick(&magsManager);
    routineTick(&display.routine);

    canTimer();
}

void appInit()
{
    on(LED);
    magsManager.init();
    displayInit();
    canInit();
}

void appLoop()
{
    if (counter >= 1000) {
        //off(LED);
        counter = 0;
    }
    else if (counter >= 900) {
        //on(LED);
    }

#ifndef MGPS_CAN_MASTER
    magsManager.loop();
#endif

    routineRun(&display.routine);
    canLoop();
}
