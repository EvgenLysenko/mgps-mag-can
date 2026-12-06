#include "mags.h"
#include "magsInit.h"
#include "rm3100.h"
#include "common/I2cInterface.h"

extern I2cInterface magsI2cInterface;
static Routine* const routine = &magsManager;
static I2cInterface& interface = magsI2cInterface;

void magsInitRestart();

static void ccrInitMagNext();

static void ccrReadStart();
static void ccrReadNext();
static void ccrRead();
static void ccrWrite();
static void ccrReadFinish();
static void ccrCheckRead();
static void ccrCheckFinish();

static void magsInitCcrFinished();

static inline unsigned short swap(unsigned short value) {
    return (unsigned short)(((0x00FF & value) << 8) | ((0xFF00 & value) >> 8));
}

void magsInitCcrStart()
{
    MagsManager::magBegin();
    routineNext(routine, ccrInitMagNext);
}

static void ccrInitOnTimeout()
{
    MagsManager::mag->available = false;
    routineNext(routine, ccrInitMagNext);

    if (interface.isError())
        interface.resetError();
}

void ccrInitMagNext()
{
    if (MagsManager::magNext()) {
        if (MagsManager::mag->available)
            routineNext(routine, ccrReadStart);
        else
            routineNext(routine, ccrInitMagNext);
    }
    else {
        routineNext(routine, magsInitCcrFinished);
    }
}

// read CCR registers
static void ccrReadStart()
{
    MagsManager::currentCcrBegin();
    routineNext(routine, ccrReadNext);
}

static void ccrReadNext()
{
    if (MagsManager::currentCcrNext())
        routineNextTimeout(routine, ccrRead, 250);
    else
        routineNext(routine, ccrInitMagNext);
}

static void ccrRead()
{
    if (magsI2cInterface.receiveFrom(MagsManager::getAddress(), MagsManager::getCurrentCcrReg(), 2)) {
        routineNextTimeout(routine, ccrReadFinish, 250);
    }
    else if (routineIsTimeout(routine)) {
        ccrInitOnTimeout();
    }
}

static void ccrReadFinish()
{
    if (magsI2cInterface.isReceived()) {
        MagsManager::setCurrentCcr(magsI2cInterface.getU16());

        if (MagsManager::getCurrentCcr() != MagsManager::ccr) {
            routineNextTimeout(routine, ccrWrite, 250);
        }
        else {
            routineNext(routine, ccrReadNext);
        }
    }
    else if (routineIsTimeout(routine)) {
        ccrInitOnTimeout();
    }
}

static void ccrWrite()
{
    if (magsI2cInterface.tryWriteTo16(MagsManager::getAddress(), MagsManager::getCurrentCcrReg(), swap(MagsManager::ccr))) {
        routineNextTimeout(routine, ccrCheckRead, 250);
    }
    else if (routineIsTimeout(routine)) {
        ccrInitOnTimeout();
    }
}

static void ccrCheckRead()
{
    if (magsI2cInterface.receiveFrom(MagsManager::getAddress(), MagsManager::getCurrentCcrReg(), 2)) {
        routineNextTimeout(routine, ccrCheckFinish, 250);
    }
    else if (routineIsTimeout(routine)) {
        ccrInitOnTimeout();
    }
}

static void ccrCheckFinish()
{
    if (magsI2cInterface.isReceived()) {
        MagsManager::setCurrentCcr(magsI2cInterface.getU16());

        routineNext(routine, ccrReadNext);
    }
    else if (routineIsTimeout(routine)) {
        ccrInitOnTimeout();
    }
}

static void magsInitCcrFinished()
{
    MagsManager::initIsFinished = true;

    if (magsManager.isAnyMagsAvailable()) {
        routineNext(routine, magsReadStart);
    }
    else {
        routineNext(routine, magsInitRestart);
    }
}
