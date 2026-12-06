#ifndef __MAGS_H__
#define __MAGS_H__

#include "common/routine.h"

#define MAGS_SIZE 2

typedef struct MagVector
{
    long x;
    long y;
    long z;
} MagVector;

typedef struct RM3100: public MagVector
{
    unsigned short address;
    unsigned short ccx;
    unsigned short ccy;
    unsigned short ccz;
    unsigned char revId;
    unsigned long time;

    unsigned char status;
    bool dataIsReady;
    bool available;
} RM3100;

class MagsManager : public Routine {
public:
    MagsManager() {}

    typedef RM3100 Mag;

    void init();
    void loop();

    static unsigned short ccr;

    static Mag mags[MAGS_SIZE];

    static Mag* mag;
    static Mag* const magEnd;
    static short magIdx;

    static void magBegin() { mag = 0; }
    static bool magNext();
    static bool magNextAvailable();
    static bool isMag() { return mag && mag != magEnd; }
    static bool isMagsAvailable();
    static bool isAnyMagsAvailable();

    static bool hasAnyMagsUnavailable;

    static unsigned short getAddress() { return mag->address; }

    static unsigned short* currentCcr;
    static unsigned char currentCcrReg;
    static const unsigned char CURRENT_CCR_REG_END;

    static bool isCurrentCcr() { return currentCcrReg && currentCcrReg != CURRENT_CCR_REG_END; }
    static void currentCcrBegin() {
        currentCcr = 0;
        currentCcrReg = 0;
    }
    static bool currentCcrNext();
    static unsigned short getCurrentCcr() { return *currentCcr; }
    static void setCurrentCcr(unsigned short ccr) { *currentCcr = ccr; }
    static unsigned char getCurrentCcrReg() { return currentCcrReg; }

    static bool initIsFinished;
    void initStart();

    static void setAllDataReady(bool ready);
    static bool isAllMagsDataReady();
    static bool isAllMagsStatusRecevied();

    unsigned long time = 0;
    unsigned short counter = 0;
    unsigned short fps = 0;

    unsigned short getCcr() {
        return mags[0].ccx;
    }

    void setCcr(unsigned short ccr);
};

extern MagsManager magsManager;

#endif
