#ifndef __TIME_UTILS_H__
#define __TIME_UTILS_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t getTime();

#ifdef __cplusplus
}
#endif

class TimeUtils
{
public:
    static uint32_t getTime() {
        return ::getTime();
    }

    static bool isTimeout(uint32_t operationTime, uint32_t timeout, uint32_t currentTime)
    {
        return operationTime + timeout < currentTime;
    }

    static bool isTimeout(uint32_t operationTime, uint32_t timeout)
    {
        return isTimeout(operationTime, timeout, getTime());
    }

    static bool isTimeoutPlus(uint32_t& operationTime, uint32_t timeout)
    {
        const uint32_t curTime = getTime();

        if (isTimeout(operationTime, timeout, curTime)) {
            operationTime = curTime;
            return true;
        }
        else {
            return false;
        }
    }

    static bool isTimeoutPlus(uint32_t& operationTime, uint32_t timeout, uint32_t currentTime)
    {
        if (isTimeout(operationTime, timeout, currentTime)) {
            operationTime = currentTime;
            return true;
        }
        else {
            return false;
        }
    }
};

#endif
