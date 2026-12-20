#include "mags.h"
#include "rm3100.h"
#include "utils/TimeUtils.h"
#include "common/I2cInterface.h"
#include "board.h"

extern I2cInterface magsI2cInterface;
static Routine* const routine = &magsManager;
static I2cInterface& interface = magsI2cInterface;

void magsInitRestart();

static void requestStatusNextMag();
static void requestSend();

static void statusStart();
static void statusNextMag();
static void statusRequest();
static void onStatusDataReceived();
static void statusDataReceiveTimeoutCheck();

static void readStart();
static void readNext();
static void read();
static void onMagDataReceived();
static void magDataReceiveTimeoutCheck();
static void readFinished();

static void onRxUnknown()
{
    interface.onRxCplt = onRxUnknown;
}

void magsReadStart()
{
    MagsManager::hasAnyMagsUnavailable = false;

    MagsManager::magBegin();

    if (MAGS_SIZE == 1) {
        MagsManager::magNext();
        routineNextTimeout(routine, requestSend, 200);
    }
    else
        routineNext(routine, requestStatusNextMag);
}

// start poll
void requestStatusNextMag()
{
    if (MagsManager::magNext()) {
        if (!MagsManager::mag->available) {
            MagsManager::hasAnyMagsUnavailable = true;

            routineNext(routine, requestStatusNextMag);
        }
        else
            routineNextTimeout(routine, requestSend, 200);
    }
    else {
        routineNextWait(routine, statusStart, 1);
    }
}

static void requestSend()
{
    if (interface.tryWriteTo8(MagsManager::getAddress(), RM3100_POLL, RM3100_POLL_X | RM3100_POLL_Y | RM3100_POLL_Z)) {
        if (MAGS_SIZE == 1)
            routineNextWait(routine, statusStart, 1);
        else
            routineNext(routine, requestStatusNextMag);
    }
    else if (routine->isTimeout()) {
        MagsManager::hasAnyMagsUnavailable = true;
        MagsManager::mag->available = false;
        MagsManager::mag->dataIsReady = false;
        MagsManager::mag->x = 0;
        MagsManager::mag->y = 0;
        MagsManager::mag->z = 0;

        routineNext(routine, requestStatusNextMag);
    }
}

// status
static void statusStart()
{
    MagsManager::setAllDataReady(false);
    MagsManager::magBegin();

    if (MAGS_SIZE == 1) {
        MagsManager::magNext();
        routineNextTimeout(routine, statusRequest, 200);
    }
    else
        routineNext(routine, statusNextMag);
}

static void statusNextMag()
{
    if (MagsManager::magNext()) {
        if (MagsManager::mag->dataIsReady)
            routineNext(routine, statusNextMag);
        else
            routineNextTimeout(routine, statusRequest, 200);
    }
    else {
        if (MagsManager::isAllMagsStatusRecevied())
            routineNext(routine, readStart);
        else
            routineNext(routine, statusStart);
    }
}

static void statusRequest()
{
    if (interface.receiveFrom(MagsManager::getAddress(), RM3100_STATUS, 1, onStatusDataReceived)) {
        routineNextTimeout(routine, statusDataReceiveTimeoutCheck, 200);
    }
    else if (routine->isTimeout()) {
        if (interface.isError())
            interface.resetError();

        MagsManager::hasAnyMagsUnavailable = true;

        MagsManager::mag->available = false;
        MagsManager::mag->dataIsReady = false;

        routineNext(routine, statusNextMag);
    }
}

// rx intrupt
static void onStatusDataReceived()
{
    interface.onRxCplt = onRxUnknown;

    MagsManager::mag->status = interface.getU8();

    if ((MagsManager::mag->status & RM3100_STATUS_DRDY_READY) == RM3100_STATUS_DRDY_READY)
        MagsManager::mag->dataIsReady = true;

    MagsManager::mag->available = true;
}

static void statusDataReceiveTimeoutCheck()
{
    if (interface.isReceived()) {
        if (MAGS_SIZE == 1) {
            if (MagsManager::mag->dataIsReady)
                readStart();
            else
                routineNextTimeout(routine, statusRequest, 200);

        }
        else
            statusNextMag();
    }
    else if (routine->isTimeout()) {
        if (interface.isError())
            interface.resetError();

        MagsManager::hasAnyMagsUnavailable = true;

        MagsManager::mag->available = false;
        MagsManager::mag->dataIsReady = false;

        routineNext(routine, statusNextMag);
    }
}

// read
static void readStart()
{
    magsManager.time = TimeUtils::getTime();
    MagsManager::magBegin();

    if (MAGS_SIZE == 1) {
        MagsManager::magNext();
        routineNextTimeout(routine, read, 200);
    }
    else
        routineNext(routine, readNext);
}

static void readNext()
{
    if (MagsManager::magNext()) {
        routineNextTimeout(routine, read, 200);
    }
    else {
        ++magsManager.counter;

        if (MagsManager::hasAnyMagsUnavailable)
            routineNext(routine, magsInitRestart);
        else {
            routineNext(routine, readFinished);
            //routineNext(routine, magsReadStart);
        }
    }
}

static void read()
{
    if (interface.receiveFrom(MagsManager::getAddress(), RM3100_MX, 9, onMagDataReceived)) {
        routineNextTimeout(routine, magDataReceiveTimeoutCheck, 200);
    }
    else if (routine->isTimeout()) {
        if (interface.isError())
            interface.resetError();

        MagsManager::hasAnyMagsUnavailable = true;
        MagsManager::mag->available = false;
        MagsManager::mag->dataIsReady = false;

        routineNext(routine, readNext);
    }
}

static long makeLongFrom24(unsigned char b2, unsigned char b1, unsigned char b0)
{
    return ((long)(((((unsigned long)b2) << 24) & 0xFF000000) | ((((unsigned long)b1) << 16) & 0x00FF0000) | (((unsigned short)b0 << 8) & 0xFF00))) >> 8;
}

// rx intrupt
static void onMagDataReceived()
{
    interface.onRxCplt = onRxUnknown;

    const unsigned char* buf = interface.getRx();

    const long mx = makeLongFrom24(buf[0], buf[1], buf[2]);
    const long my = makeLongFrom24(buf[3], buf[4], buf[5]);
    const long mz = makeLongFrom24(buf[6], buf[7], buf[8]);

    MagsManager::mag->x = mx;
    MagsManager::mag->y = my;
    MagsManager::mag->z = mz;


    //toggle(LED);
    //magsLogger.addMag(MagsManager::magIdx, TimeUtils::getTime(), mx, my, mz);

    //MagsManager::mag->received = true;
}

static void magDataReceiveTimeoutCheck()
{
    if (interface.isReceived()) {
        if (MAGS_SIZE == 1)
            readFinished();
        else
            readNext();
    }
    else if (routine->isTimeout()) {
        if (interface.isError())
            interface.resetError();

        MagsManager::hasAnyMagsUnavailable = true;
        MagsManager::mag->available = false;
        MagsManager::mag->dataIsReady = false;

        routineNext(routine, readNext);
    }
}

static void readFinished()
{
    off(LED);
    //routineNext(routine, magsReadStart);
    routineFinish(routine);
}