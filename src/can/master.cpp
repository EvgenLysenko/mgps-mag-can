#include "board.h"
#include "can.h"

#ifdef MGPS_CAN_MASTER

extern uint16_t displayValue;
extern int16_t mx;
extern int16_t my;
extern int16_t mz;

extern uint16_t canDataCounter;
//extern uint16_t canDataFps;

/* USER CODE BEGIN PV */
static CAN_TxHeaderTypeDef TxHeader;
static uint32_t TxMailbox;

static CAN_RxHeaderTypeDef RxHeader;
static uint8_t RxData[8];

volatile uint8_t data_received_flag = 0;

void CAN_Master_Init(void) {
    // 1. Configure Filter to accept reply ID 0x101
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    sFilterConfig.FilterIdHigh = (0x201 << 5);
    sFilterConfig.FilterIdLow = 0x0000;
    sFilterConfig.FilterMaskIdHigh = (0x7FF << 5);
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

void Request_Slave_Data(uint32_t slave_id) {
    TxHeader.StdId = slave_id;
    TxHeader.ExtId = 0;
    TxHeader.RTR = CAN_RTR_REMOTE; // <--- Marks this frame as a DATA REQUEST
    TxHeader.IDE = CAN_ID_STD;
    TxHeader.DLC = 8;              // Expected number of bytes from slave
    TxHeader.TransmitGlobalTime = DISABLE;

    // Dummy pointer (NULL or empty array) since Remote Frames carry 0 data bytes
    uint8_t dummy[8] = {0};
    HAL_CAN_AddTxMessage(&hcan, &TxHeader, dummy, &TxMailbox);
}

static inline unsigned char toFirst(const uint16_t value)
{
    return (unsigned char)(value & 0x00FF);
}

static inline unsigned char toSecond(const uint16_t value)
{
    return (unsigned char)((value & 0xFF00) >> 8);
}

static inline int16_t fromBuf2i16(const unsigned char* buf)
{
    return (int16_t)(buf[0] | (buf[1] << 8));
}

// Interrupt Callback: Fires when Slave replies with Data Frame
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK) {
        if (RxHeader.StdId == 0x201 && RxHeader.RTR == CAN_RTR_DATA) {
            // RxData[0..3] now holds {0xDE, 0xAD, 0xBE, 0xEF}
            data_received_flag = 1;

            mx = fromBuf2i16(RxData + 2);
            my = fromBuf2i16(RxData + 4);
            mz = fromBuf2i16(RxData + 6);

            ++canDataCounter;
        }
    }
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    data_received_flag = 2;
}


static uint32_t counter = 0;

void canTimer()
{
    ++counter;
}

void canInit()
{
    CAN_Master_Init();
}

void canLoop()
{
    if (counter >= 10) {
        toggle(LED);
        counter = 0;
        Request_Slave_Data(0x101);
    }

    if (data_received_flag) {
        data_received_flag = 0;
        toggle(LED);
    }
}

#endif
