#include "board.h"
#include "can.h"
#include "canCommands.h"
#include "mags/mags.h"

#ifdef MGPS_CAN_SLAVE

#ifndef CAN_SLAVE_ID
#if MGPS_CAN_SLAVE > 0 && MGPS_CAN_SLAVE < 10
#define CAN_SLAVE_ID MGPS_CAN_SLAVE
#else
#define CAN_SLAVE_ID CAN_DATA_RESPONSE_MIN
#endif
#endif

Routine canRoutine;
Routine* const routine = &canRoutine;

uint16_t canRequestId = 0;

extern uint16_t displayValue;
extern int16_t mx;
extern int16_t my;
extern int16_t mz;
extern uint16_t timeoutCounter;
extern uint16_t errorCounter;
extern uint16_t magsInterval;
extern uint8_t canId;
extern uint8_t magAddress;


extern "C" {
uint32_t getTime();
}

uint32_t startMagTime = 0;

/* USER CODE BEGIN PV */
static CAN_RxHeaderTypeDef rxHeader;
static uint8_t rxData[8];

static CAN_TxHeaderTypeDef txHeader;
static uint8_t txData[8];
static uint32_t txMailbox;
/* USER CODE END PV */

static uint16_t timouts[5] = {0};
static uint16_t error[5] = {0};

static void onCanRequested();

void CAN_Slave_Init(void)
{
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    sFilterConfig.FilterIdHigh = (0x100 << 5);
    sFilterConfig.FilterIdLow = 0x0000;
    sFilterConfig.FilterMaskIdHigh = (0x7FF << 5);  // Match all 11 bits strictly
    sFilterConfig.FilterMaskIdLow = 0x0000;
    sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
    sFilterConfig.FilterActivation = ENABLE;

    if (HAL_CAN_ConfigFilter(&hcan, &sFilterConfig) != HAL_OK) {
        Error_Handler();
    }

    // 2. Start CAN and enable RX FIFO 0 Interrupt
    if (HAL_CAN_Start(&hcan) != HAL_OK) {
        Error_Handler();
    }
    if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) {
        Error_Handler();
    }
}

static inline unsigned char toFirst(const int16_t value)
{
    return (unsigned char)(value & 0x00FF);
}

static inline unsigned char toSecond(const int16_t value)
{
    return (unsigned char)((value & 0xFF00) >> 8);
}

static inline void toBuf(unsigned char* buf, const int16_t value)
{
    buf[0] = toFirst(value);
    buf[1] = toSecond(value);
}

//static inline int16_t fromBuf2i16(const unsigned char* buf)
//{
//    return (int16_t)(buf[0] | (buf[1] << 8));
//}

static inline uint16_t fromBuf2u16(const unsigned char* buf)
{
    return (uint16_t)(buf[0] | (buf[1] << 8));
}

void magsReadStart();
bool magsRequested = false;

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
        if (rxHeader.StdId == CAN_DATA_REQUEST_ALL) {
            //on(LED);
            const uint16_t requestId = fromBuf2u16(rxData);

            if (canRequestId == requestId) {
                ++error[1];
                ++errorCounter;
            }
            else if ((canRequestId + 1) < requestId) {
                ++error[2];
                ++errorCounter;
            }
            else {
                onCanRequested();
            }

            canRequestId = requestId;
        }
    }
}

void canTimer()
{
    routineTick(routine);
}

///////////////////////
static void canStart();
static void canWaitMagsRequest();
static void canWaitMagsReceived();

void canInit()
{
    CAN_Slave_Init();

    canId = CAN_SLAVE_ID;
    magAddress = magsManager.mags[0].address >> 1;

    routineReset(routine);
    routineNext(routine, canStart);
}

void canLoop()
{
    routineRun(routine);
}

static void canStart()
{
    routineSetNextTimeout(routine, canWaitMagsRequest, 1, 100);
}

//static void testResponse()
//{
//    magsRequested = false;
//
//    txHeader.StdId = CAN_DATA_RESPONSE;
//    txHeader.ExtId = 0;
//    txHeader.RTR = CAN_RTR_DATA;
//    txHeader.IDE = CAN_ID_STD;
//    txHeader.DLC = 8;
//    txHeader.TransmitGlobalTime = DISABLE;
//
//    toBuf(txData, canRequestId);
//    toBuf(txData + 2, mx);
//    toBuf(txData + 4, my);
//    toBuf(txData + 6, mz);
//
//    if (HAL_CAN_AddTxMessage(&MAGS_CAN, &txHeader, txData, &txMailbox) == HAL_OK) {
//        mx++;
//        my++;
//        mz++;
//
//        off(LED);
//        routineFinish(routine);
//    }
//}

static void canWaitMagsRequest()
{
    if (magsRequested) {
        routineSetNextTimeout(routine, canWaitMagsReceived, 1, 100);
    }
    else if (routineIsTimeout(routine)) {
        ++timeoutCounter;

        ++timouts[0];

        routineSetNextTimeout(routine, canWaitMagsRequest, 1, 100);
    }
    else {
        routineSetNext(routine, canWaitMagsRequest, 1);
    }
}

static void onCanRequested()
{
    //routineSetNext(routine, testResponse, 2);
    //return;

    if (magsManager.currentfun == 0) {
        on(LED);
        startMagTime = getTime();
        magsRequested = true;
        magsReadStart();
        //routineSetNextTimeout(routine, canWaitMagsReceived, 1, 100);
    }
    else {
        ++errorCounter;
        ++error[0];
        //routineSetNext(routine, onCanRequested, 1);
    }
}

static void canWaitMagsReceived()
{
    displayValue = magsManager.fps;
    mx = magsManager.mags[0].x;
    my = magsManager.mags[0].y;
    mz = magsManager.mags[0].z;

    if (magsRequested && MagsManager::isAllMagsDataReady()) {
        if (magsManager.currentfun == 0) {
            //off(LED);
            const uint32_t endMagTime = getTime();

            magsInterval = endMagTime - startMagTime;

            txHeader.StdId = CAN_DATA_RESPONSE_BASE + CAN_SLAVE_ID;
            txHeader.ExtId = 0;
            txHeader.RTR = CAN_RTR_DATA;
            txHeader.IDE = CAN_ID_STD;
            txHeader.DLC = 8;
            txHeader.TransmitGlobalTime = DISABLE;

            toBuf(txData, canRequestId);
            toBuf(txData + 2, mx);
            toBuf(txData + 4, my);
            toBuf(txData + 6, mz);

            if (HAL_CAN_AddTxMessage(&MAGS_CAN, &txHeader, txData, &txMailbox) == HAL_OK) {
                MagsManager::setAllDataReady(false);
                magsRequested = false;
                //off(LED);
                if (magsManager.currentfun != 0) {
                    ++errorCounter;
                    ++error[3];
                }
                routineSetNextTimeout(routine, canWaitMagsRequest, 1, 100);
            }
        }
    }
    else if (routineIsTimeout(routine)) {
        ++timouts[1];
        ++timeoutCounter;

        if (magsManager.currentfun == 0) {
            magsReadStart();
            canStart();
            return;
        }
        else {
            routineSetNextTimeout(routine, canWaitMagsReceived, 1, 100);
        }
    }
}

#endif
