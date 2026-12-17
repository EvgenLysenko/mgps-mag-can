#include "mags.h"
#include "magsInit.h"
#include "rm3100.h"
#include "common/routine.h"
#include "common/I2cInterface.h"

extern I2cInterface magsI2cInterface;
static Routine* const routine = &magsManager;
static I2cInterface& interface = magsI2cInterface;

static void magsInitMagNext();
static void magsInitSendRevId();
static void magsInitReceiveRevId();
static void magsInitFinished();

void magsInitStart()
{
    MagsManager::magBegin();
    routineNext(routine, magsInitMagNext);
}

void magsInitRestart()
{
    routineNextWait(routine, magsInitStart, 1000);
}

static void magsInitMagNext()
{
    if (MagsManager::magNext()) {
        routineSetNextTimeout(routine, magsInitSendRevId, 10, 200);
    }
    else {
        routineNext(routine, magsInitFinished);
    }
}

// read revision id
void magsInitSendRevId()
{
    if (magsI2cInterface.receiveFrom(MagsManager::mag->address, RM3100_REVID, 1)) {
        routineNextTimeout(routine, magsInitReceiveRevId, 1000);
    }
    else if (routineIsTimeout(routine)) {
        MagsManager::mag->available = false;
        routineNext(routine, magsInitMagNext);

        if (interface.isError())
            interface.resetError();
    }
    else {
        routineNextWait(routine, magsInitSendRevId, 10);
    }
}

void magsInitReceiveRevId()
{
    if (magsI2cInterface.isReceived()) {
        MagsManager::mag->revId = magsI2cInterface.getU8();
        MagsManager::mag->available = true;
        routineNext(routine, magsInitMagNext);
    }
    else if (routineIsTimeout(routine)) {
        MagsManager::mag->available = false;
        routineNext(routine, magsInitMagNext);

        if (interface.isError())
            interface.resetError();
    }
}

void magsInitFinished()
{
    if (magsManager.isAnyMagsAvailable()) {
        routineNext(routine, magsInitCcrStart);
    }
    else {
        routineNext(routine, magsInitRestart);
    }
}
