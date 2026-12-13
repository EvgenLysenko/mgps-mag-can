#include "board.h"
#include "can.h"
#include "mags/mags.h"

#ifdef MGPS_CAN_SLAVE

extern uint16_t displayValue;
extern int16_t mx;
extern int16_t my;
extern int16_t mz;

/* USER CODE BEGIN PV */
static CAN_RxHeaderTypeDef RxHeader;
static uint8_t RxData[8];

static CAN_TxHeaderTypeDef TxHeader;
static uint8_t TxData[8];
static uint32_t TxMailbox;
/* USER CODE END PV */

void CAN_Slave_Init(void) {
    // 1. Configure Filter to accept ID 0x101 (both Data and Remote frames)
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    sFilterConfig.FilterIdHigh = (0x101 << 5);      // Standard ID 0x101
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

unsigned char txCounter = 0;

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

// 3. Interrupt Callback: Fires when Master requests ID 0x101
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK) {

        // Check if it is a Remote Request for ID 0x101
        if (RxHeader.StdId == 0x101 && RxHeader.RTR == CAN_RTR_REMOTE) {
            // Prepare reply Data Frame
            TxHeader.StdId = 0x201;
            TxHeader.ExtId = 0;
            TxHeader.RTR = CAN_RTR_DATA;   // Sending actual data back
            TxHeader.IDE = CAN_ID_STD;
            TxHeader.DLC = 8;              // 4 bytes payload
            TxHeader.TransmitGlobalTime = DISABLE;

            displayValue = magsManager.fps;
            mx = magsManager.mags[0].x;
            my = magsManager.mags[0].y;
            mz = magsManager.mags[0].z;

            // Example sensor payload (e.g., 0xDE, 0xAD, 0xBE, 0xEF)
            toBuf(TxData, displayValue);
            toBuf(TxData + 2, mx);
            toBuf(TxData + 4, my);
            toBuf(TxData + 6, mz);

            HAL_CAN_AddTxMessage(hcan, &TxHeader, TxData, &TxMailbox);
        }
    }
}

void canTimer()
{
}

void canInit()
{
    CAN_Slave_Init();
}

void canLoop()
{
    //if (data_received_flag) {
    //    data_received_flag = 0;
    //    toggle(LED);
    //}
}

#endif
