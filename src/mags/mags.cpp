#include "mags.h"
#include "rm3100.h"
#include "common/I2cInterface.h"
#include "magsInit.h"
#include "board.h"

#define TX_SIZE 4
#define RX_SIZE 10

#ifndef MAG_ADDRESS_1
#define MAG_ADDRESS_1   RM3100_ADDRESS_B
#endif
#ifndef MAG_ADDRESS_2
#define MAG_ADDRESS_2   RM3100_ADDRESS_A
#endif

static unsigned char magsRxBuf[RX_SIZE] = { 0 };
static unsigned char magsTxBuf[TX_SIZE] = { 0 };

I2cInterface magsI2cInterface(&MAGS_HI2C, I2cInterface::I2C_MODE_DMA, magsTxBuf, TX_SIZE, magsRxBuf, RX_SIZE);

// CCR 100: 118/132 fps (f103 debud/opt speed 100kHz)
// CCR 100: 182/208 fps (f103 debud/opt speed 400kHz)
unsigned short MagsManager::ccr = 100;
bool MagsManager::initIsFinished = false;

MagsManager magsManager;

MagsManager::Mag MagsManager::mags[MAGS_SIZE] = { 0 };

MagsManager::Mag* MagsManager::mag = 0;
MagsManager::Mag* const MagsManager::magEnd = MagsManager::mags + MAGS_SIZE;
short MagsManager::magIdx = 0;

unsigned short* MagsManager::currentCcr = 0;
unsigned char MagsManager::currentCcrReg = 0;
const unsigned char MagsManager::CURRENT_CCR_REG_END = RM3100_REVID;

bool MagsManager::hasAnyMagsUnavailable = false;

static void magsInit();

static void magsInitMag(MagsManager::Mag* mag, uint16_t address)
{
    mag->address = address;
    mag->available = false;
}

void MagsManager::init()
{
    MagsManager::initIsFinished = false;

    if (MAGS_SIZE > 0)
        magsInitMag(&MagsManager::mags[0], MAG_ADDRESS_1 << 1);
    if (MAGS_SIZE > 1)
        magsInitMag(&MagsManager::mags[1], MAG_ADDRESS_2 << 1);

    routineNext(this, magsInit);
}

void MagsManager::loop()
{
    routineRun(this);
}

static void magsInit()
{
    routineNext(&magsManager, magsInitStart);
}

bool MagsManager::magNext()
{
    if (mag == 0) {
        mag = mags;
        magIdx = 0;
    }
    else if (mag != MagsManager::magEnd) {
        ++mag;
        ++magIdx;
    }

    return isMag();
}

bool MagsManager::magNextAvailable()
{
    if (mag == 0) {
        mag = mags;

        if (!mag->available) {
            while (mag != MagsManager::magEnd && !mag->available) {
                ++mag;
            }
        }
    }
    else {
        while (mag != MagsManager::magEnd && !mag->available) {
            ++mag;
        }
    }

    return isMag();
}

bool MagsManager::isMagsAvailable()
{
    for (int i = 0; i < MAGS_SIZE; ++i) {
        if (!mags[i].available)
            return false;
    }

    return MAGS_SIZE > 0;
}

bool MagsManager::isAnyMagsAvailable()
{
    for (int i = 0; i < MAGS_SIZE; ++i) {
        if (mags[i].available)
            return true;
    }

    return false;
}

bool MagsManager::currentCcrNext()
{
    switch (currentCcrReg) {
    case 0:
        currentCcr = &mag->ccx;
        currentCcrReg = RM3100_CCX;
        break;
    case RM3100_CCX:
        currentCcr = &mag->ccy;
        currentCcrReg = RM3100_CCY;
        break;
    case RM3100_CCY:
        currentCcr = &mag->ccz;
        currentCcrReg = RM3100_CCZ;
        break;
    case RM3100_CCZ:
        currentCcr = 0;
        currentCcrReg = CURRENT_CCR_REG_END;
        break;
    default:
        currentCcr = 0;
        currentCcrReg = CURRENT_CCR_REG_END;
    }

    return isCurrentCcr();
}

void MagsManager::setAllDataReady(bool ready)
{
    for (int i = 0; i < MAGS_SIZE; ++i) {
        mags[i].dataIsReady = ready;
    }
}

bool MagsManager::isAllMagsDataReady()
{
    for (int i = 0; i < MAGS_SIZE; ++i) {
        if (!mags[i].dataIsReady)
            return false;
    }

    return true;
}

bool MagsManager::isAllMagsStatusRecevied()
{
    for (int i = 0; i < MAGS_SIZE; ++i) {
        if (!mags[i].dataIsReady && mags[i].available)
            return false;
    }

    return true;
}

//void MagsManager::setReceived(bool received)
//{
//    for (int i = 0; i < MAGS_SIZE; ++i) {
//        mags[i].received = received;
//    }
//}
//
//bool MagsManager::isReceived()
//{
//    for (int i = 0; i < MAGS_SIZE; ++i) {
//        if (!mags[i].received)
//            return false;
//    }
//
//    return true;
//}
