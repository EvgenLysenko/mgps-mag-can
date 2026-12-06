#include "routine.h"
#include "main.h"

#define ms2Ticks(ms) (uint16_t)((ms * (ROUTINE_TIM_FREQUENCY / (ROUTINE_TIM_PSC + 1) / (ROUTINE_TIM_PERIOD + 1))) / 1024)

typedef void (*Fun)();

void routineReset(Routine* routine)
{
    routine->currentfun = 0;
    routine->waitTimeTicks = 0;
    routine->timeoutTicks = 0;

    routine->isInterrupt = 0;
    routine->interruptContinueFun = 0;
    routine->timeoutNextFun = 0;
}

void routineRun(Routine* routine)
{
    if (!routine->waitTimeTicks) {
        void (*funTmp)() = 0;

        if (routine->timeoutNextFun && routineIsTimeout(routine)) {
            funTmp = routine->timeoutNextFun;
        }
        else {
            funTmp = routine->currentfun;
        }

        if (funTmp) {
            funTmp();
        }
        else if (routine->interruptContinueFun) {
            routine->isInterrupt = 0;
            routine->currentfun = routine->interruptContinueFun;
            routine->interruptContinueFun = 0;
            routine->currentfun();
        }
    }
}

void routineTick(Routine* routine)
{
    if (routine->waitTimeTicks)
        --routine->waitTimeTicks;

    if (routine->timeoutTicks)
        --routine->timeoutTicks;
}

void routineNextWait(Routine* routine, void (*fun)(), unsigned short waitTimeMs)
{
    routine->waitTimeTicks = ms2Ticks(waitTimeMs);

    routine->currentfun = fun;
}

void routineNextTimeout(Routine* routine, void (*fun)(), unsigned short timeoutMs)
{
    routine->timeoutTicks = ms2Ticks(timeoutMs);
    routine->timeoutNextFun = 0;

    routine->currentfun = fun;
}

void routineNextTimeoutNext(Routine* routine, void (*fun)(), unsigned short timeoutMs, void (*timeoutFun)())
{
    routine->timeoutTicks = ms2Ticks(timeoutMs);
    routine->timeoutNextFun = timeoutFun;

    routine->currentfun = fun;
}

void routineNextTimeoutNextWait(Routine* routine, void (*fun)(), unsigned short waitTimeMs, unsigned short timeoutMs, void (*timeoutFun)())
{
    routine->waitTimeTicks = ms2Ticks(waitTimeMs);

    routine->timeoutTicks = ms2Ticks(timeoutMs);
    routine->timeoutNextFun = timeoutFun;

    routine->currentfun = fun;
}

void routineSetNext(Routine* routine, Fun fun, unsigned short waitTimeMs)
{
    routine->waitTimeTicks = ms2Ticks(waitTimeMs);

    routine->currentfun = fun;
}

void routineSetNextTimeout(Routine* routine, void (*fun)(), unsigned short waitTimeMs, unsigned short timeoutMs)
{
    routine->waitTimeTicks = ms2Ticks(waitTimeMs);
    routine->timeoutTicks = ms2Ticks(timeoutMs);
    routine->timeoutNextFun = 0;

    routine->currentfun = fun;
}

void routineSetTimeout(Routine* routine, unsigned short timeoutMs)
{
    routine->timeoutTicks = timeoutMs;
}

inline void routineSetTimeoutNext(Routine* routine, unsigned short timeoutMs, void (*timeoutFun)())
{
    routine->timeoutTicks = timeoutMs;
    routine->timeoutNextFun = timeoutFun;
}

unsigned char routineInject(Routine* routine, Fun fun)
{
    if (!routine->isInterrupt || !routine->currentfun) {
        routine->isInterrupt = 1;
        routine->interruptContinueFun = routine->currentfun;
        routine->currentfun = fun;

        return 1;
    }

    return 0;
}

void routineFinish(Routine* routine)
{
    routine->isInterrupt = 0;
    routine->currentfun = 0;
}

unsigned char routineInvoke(Routine* routine, Fun fun)
{
    if (!routine->isInterrupt || !routine->currentfun) {
        routine->currentfun = fun;

        return 1;
    }

    return 0;
}

unsigned char routineInvokeWait(Routine* routine, Fun fun, short waitTime)
{
    if (!routine->isInterrupt || !routine->currentfun) {
        routine->currentfun = fun;

        return 1;
    }

    return 0;
}
