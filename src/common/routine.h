#ifndef __ROUTINE_H__
#define __ROUTINE_H__

//#define ms2Ticks(timeMs) (timeMs)

typedef struct Routine {
    void (*currentfun)();
    unsigned short waitTimeTicks;
    unsigned short timeoutTicks;

    unsigned short isInterrupt;
    void (*interruptContinueFun)();

#ifdef __cplusplus
    //typedef void (Routine::*RoutineFun)();
    //RoutineFun currentFun;

    bool isRun() { return currentfun != 0; }
    bool isTimeout() { return timeoutTicks == 0; }
    //void next(RoutineFun fun) {
    //    currentFun = fun;
    //}
#endif
    void (*timeoutNextFun)();
} Routine;

#ifdef __cplusplus
extern "C" {
#endif
void routineRun(Routine* routine);
void routineTick(Routine* routine);

void routineReset(Routine* routine);

inline unsigned char routineIsRun(Routine* routine) {
    return routine->currentfun != 0;
}

inline unsigned char routineIsFinished(Routine* routine) {
    return routine->currentfun == 0;
}

inline void routineNext(Routine* routine, void (*fun)()) {
    routine->currentfun = fun;
}

void routineNextWait(Routine* routine, void (*fun)(), unsigned short waitTimeMs);

void routineNextTimeout(Routine* routine, void (*fun)(), unsigned short timeoutMs);
void routineNextTimeoutNext(Routine* routine, void (*fun)(), unsigned short timeoutMs, void (*timeoutFun)());
void routineNextWaitTimeoutNext(Routine* routine, void (*fun)(), unsigned short waitTimeMs, unsigned short timeoutMs, void (*timeoutFun)());

void routineSetNext(Routine* routine, void (*fun)(), unsigned short waitTimeMs);
void routineSetNextTimeout(Routine* routine, void (*fun)(), unsigned short waitTimeMs, unsigned short timeoutMs);

unsigned char routineInject(Routine* routine, void (*fun)());
void routineFinish(Routine* routine);

unsigned char routineInvoke(Routine* routine, void (*fun)());
unsigned char routineInvokeWait(Routine* routine, void (*fun)(), short waitTimeMs);

void routineSetTimeout(Routine* routine, unsigned short timeoutMs);
void routineSetTimeoutNext(Routine* routine, unsigned short timeoutMs, void (*timeoutFun)());

inline unsigned char routineIsTimeout(Routine* routine) {
    return routine->timeoutTicks == 0;
}

#ifdef __cplusplus
}
#endif

#endif
