#include "board.h"
#include "can.h"

#ifdef MGPS_CAN_LOOPBACK

/* USER CODE BEGIN PV */
static CAN_TxHeaderTypeDef TxHeader;
static uint8_t TxData[4] = {0x11, 0x22, 0x33, 0x44};
static uint32_t TxMailbox;

static CAN_RxHeaderTypeDef RxHeader;
static uint8_t RxData[8];
static volatile uint8_t loopback_ok = 0;
/* USER CODE END PV */

void CAN_Loopback_Init(void) {
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    sFilterConfig.FilterIdHigh = (0x101 << 5);
    sFilterConfig.FilterIdLow = 0x0000;
    sFilterConfig.FilterMaskIdHigh = (0x7FF << 5);
    sFilterConfig.FilterMaskIdLow = 0x0000;
    sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
    sFilterConfig.FilterActivation = ENABLE;

    if (HAL_CAN_ConfigFilter(&hcan, &sFilterConfig) != HAL_OK) Error_Handler();
    if (HAL_CAN_Start(&hcan) != HAL_OK) Error_Handler();
    if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) Error_Handler();
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK) {
        if (RxHeader.StdId == 0x101 && RxData[0] == 0x11 && RxData[3] == 0x44) {
            loopback_ok = 1;
        }
    }
}

static short counter = 0;

void canTimer()
{
    ++counter;
}

void canInit()
{
    CAN_Loopback_Init();
}

void canLoop()
{
    if (counter >= 500) {
        counter = 0;

        TxHeader.StdId = 0x101;
        TxHeader.RTR = CAN_RTR_DATA;
        TxHeader.IDE = CAN_ID_STD;
        TxHeader.DLC = 4;
        TxHeader.TransmitGlobalTime = DISABLE;

        HAL_CAN_AddTxMessage(&hcan, &TxHeader, TxData, &TxMailbox);
        //HAL_Delay(250);

        if (loopback_ok) {
            loopback_ok = 0;
            toggle(LED);
        }
    }
}

#endif
