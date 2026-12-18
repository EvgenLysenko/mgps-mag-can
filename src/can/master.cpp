#include "board.h"
#include "can.h"
#include "canCommands.h"
#include "common/routine.h"

#ifdef MGPS_CAN_MASTER

Routine canRoutine;
Routine* const routine = &canRoutine;

uint16_t canRequestId = 0;

void canInit();

static void canWaitResponses();
static void canStart();
static void canRequest();
static void canWaitResponses();

extern uint16_t displayValue;
extern int16_t mx;
extern int16_t my;
extern int16_t mz;
extern uint16_t timeoutCounter;
extern uint16_t errorCounter;

extern uint16_t canDataCounter;

/* USER CODE BEGIN PV */
static CAN_TxHeaderTypeDef txHeader;
static uint8_t txData[8];
static uint32_t txMailbox;

static CAN_RxHeaderTypeDef rxHeader;
static uint8_t rxData[8];

uint16_t data_received_flag = 0;

void CAN_Master_Init(void) {
    // 1. Configure Filter to accept reply ID 0x101
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    sFilterConfig.FilterIdHigh = (0x100 << 5);
    sFilterConfig.FilterIdLow = 0x0000;
    sFilterConfig.FilterMaskIdHigh = (0x7F8 << 5);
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

static inline int16_t fromBuf2i16(const unsigned char* buf)
{
    return (int16_t)(buf[0] | (buf[1] << 8));
}

static inline uint16_t fromBuf2u16(const unsigned char* buf)
{
    return (uint16_t)(buf[0] | (buf[1] << 8));
}

HAL_StatusTypeDef Request_Slave_Data(uint32_t slave_id)
{
    ++canRequestId;

    txHeader.StdId = slave_id;
    txHeader.ExtId = 0;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.IDE = CAN_ID_STD;
    txHeader.DLC = 2;
    txHeader.TransmitGlobalTime = DISABLE;

    toBuf(txData, canRequestId);

    return HAL_CAN_AddTxMessage(&hcan, &txHeader, txData, &txMailbox);
}

static HAL_StatusTypeDef rerequest()
{
    return HAL_CAN_AddTxMessage(&hcan, &txHeader, txData, &txMailbox);
}

// Interrupt Callback: Fires when Slave replies with Data Frame
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    while (HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0) > 0) {
        if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
            if (rxHeader.StdId >= CAN_DATA_RESPONSE_MIN && rxHeader.StdId <= CAN_DATA_RESPONSE_MAX && rxHeader.RTR == CAN_RTR_DATA) {
                //uint8_t slaveId = rxHeader.StdId - CAN_DATA_RESPONSE;

                uint16_t requestId = fromBuf2u16(rxData);
                mx = fromBuf2i16(rxData + 2);
                my = fromBuf2i16(rxData + 4);
                mz = fromBuf2i16(rxData + 6);

                if (routine->currentfun == canWaitResponses || routine->currentfun == canRequest) {
                    data_received_flag = rxHeader.StdId;
                    ++canDataCounter;
                    off(LED);

                    if (requestId != canRequestId) {
                        ++errorCounter;
                    }
                }
                else {
                    ++errorCounter;
                }
            }
            else {
                ++errorCounter;
            }
        }
        else {
            ++errorCounter;
        }
    }
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    ++errorCounter;

    routineSetNext(routine, canInit, 1000);
}

void canTimer()
{
    routineTick(routine);
}

///////////////////////

void canInit()
{
    CAN_Master_Init();

    data_received_flag = 0;

    routineReset(routine);
    routineSetNext(routine, canStart, 250);
}

void canLoop()
{
    routineRun(routine);
}

static void canStart()
{
    routineNextTimeout(routine, canRequest, 100);
}

static void canRestart()
{
    data_received_flag = 0;

    routineReset(routine);
    routineNext(routine, canStart);
}

static void canRequest()
{
    HAL_StatusTypeDef result = HAL_OK;

    if ((result = Request_Slave_Data(CAN_DATA_REQUEST_ALL)) == HAL_OK) {
        on(LED);
        data_received_flag = 0;
        //result = rerequest();
        routineSetNextTimeout(routine, canWaitResponses, 1, 100);
    }
    else if (routineIsTimeout(routine)) {
        ++timeoutCounter;

        routineNextTimeout(routine, canRequest, 100);
    }
}

static void canWaitResponses()
{
    if (data_received_flag >= CAN_DATA_RESPONSE_MIN && data_received_flag <= CAN_DATA_RESPONSE_MAX) {
        data_received_flag = 0;
        routineNext(routine, canRequest);
    }
    else if (routineIsTimeout(routine)) {
        ++timeoutCounter;

        routineNext(routine, canRestart);
    }
}

#endif
