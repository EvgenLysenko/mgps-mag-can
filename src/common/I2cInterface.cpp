#include "I2cInterface.h"
#include <string.h>

#define I2C_TIMOUT 1000

I2cInterface* I2cInterface::i2cInterfaces[I2C_INTERFACE_COUNT] = {0};

I2cInterface::I2cInterface(I2C_HandleTypeDef* hi2c, I2C_MODE i2cMode, unsigned char* tx, unsigned short txSize, unsigned char* rx, unsigned short rxSize)
   :hi2c(hi2c), i2cMode(i2cMode), tx(tx), txSize(txSize), rx(rx), rxSize(rxSize)
{
    registerI2cInterface(this);
}

void I2cInterface::registerI2cInterface(I2cInterface* i2cInterface)
{
    for (int i = 0; i < I2C_INTERFACE_COUNT; ++i) {
        if (!i2cInterfaces[i]) {
            i2cInterfaces[i] = i2cInterface;
            break;
        }
        else if (i2cInterfaces[i] == i2cInterface)
            break;
    }
}

I2cInterface* I2cInterface::getI2cInterface(I2C_HandleTypeDef* hi2c)
{
    for (int i = 0; i < I2C_INTERFACE_COUNT; ++i) {
        if (i2cInterfaces[i]) {
            if (i2cInterfaces[i]->hi2c == hi2c)
                return i2cInterfaces[i];
        }
        else {
            return 0;
        }
    }

    return 0;
}

// interrupt handlers
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    I2cInterface* i2cInterface = I2cInterface::getI2cInterface(hi2c);
    if (i2cInterface)
        i2cInterface->onMasterTxCpltCallback();
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    I2cInterface* i2cInterface = I2cInterface::getI2cInterface(hi2c);
    if (i2cInterface)
        i2cInterface->onMasterRxCpltCallback();
}

void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    I2cInterface* i2cInterface = I2cInterface::getI2cInterface(hi2c);
    if (i2cInterface)
        i2cInterface->onMemTxCpltCallback();
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    I2cInterface* i2cInterface = I2cInterface::getI2cInterface(hi2c);
    if (i2cInterface)
        i2cInterface->onMemRxCpltCallback();
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    I2cInterface* i2cInterface = I2cInterface::getI2cInterface(hi2c);
    if (i2cInterface)
        i2cInterface->onErrorCallback();
}

//unsigned char I2cInterface::isReadyToSend()
//{
//#ifdef _I2C_DMA
//    return isReady() && txSendLeft == 0;
//#else
//    return isReady();
//#endif
//}

//unsigned char I2cInterface::isReceived()
//{
//#ifdef _I2C_DMA
//    return isReady() && (rxReceived || rxToReceive == 0);
//#else
//    return isReady();
//#endif
//}

unsigned char I2cInterface::tryWriteTo8(unsigned char address, unsigned char regAddress, unsigned char message)
{
    if (!isReady())
        return 0;

    if (txSendLeft == 0) {
        txSendLeft = 1;

        tx[0] = message;

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Mem_Write_DMA(hi2c, address, regAddress, 1, tx, 1);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Mem_Write_IT(hi2c, address, regAddress, 1, tx, 1);
        else {
            result = HAL_I2C_Mem_Write(hi2c, address, regAddress, 1, tx, 1, I2C_TIMOUT);
            txSendLeft = 0;
        }

        if (result == HAL_OK) {
            return 1;
        }
        else {
            txSendLeft = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}

unsigned char I2cInterface::tryWriteTo16(unsigned char address, unsigned char regAddress, unsigned short message)
{
    if (!isReady())
        return 0;

    if (txSendLeft == 0) {
        txSendLeft = 2;

        tx[0] = (unsigned char)(message & 0x00FF);
        tx[1] = (unsigned char)((message >> 8) & 0x00FF);

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Mem_Write_DMA(hi2c, address, regAddress, 1, tx, 2);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Mem_Write_IT(hi2c, address, regAddress, 1, tx, 2);
        else {
            result = HAL_I2C_Mem_Write(hi2c, address, regAddress, 1, tx, 2, I2C_TIMOUT);
            txSendLeft = 0;
        }

        if (result == HAL_OK) {
            return 1;
        }
        else {
            txSendLeft = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}

unsigned char I2cInterface::tryWrite(unsigned char address, const unsigned char* message, unsigned short size)
{
    if (!isReady())
        return 0;

    if (txSendLeft == 0) {
        if (size > txSize)
            size = txSize;

        txSendLeft = size;

        memcpy(tx, message, size);

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Master_Transmit_DMA(hi2c, address, tx, size);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Master_Transmit_IT(hi2c, address, tx, size);
        else {
            result = HAL_I2C_Master_Transmit(hi2c, address, tx, size, I2C_TIMOUT);
            txSendLeft = 0;
        }

        if (result == HAL_OK) {
            return 1;
        }
        else {
            txSendLeft = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}

unsigned char I2cInterface::tryRead(unsigned char address, unsigned short size, void (*onRxCplt)())
{
    if (!isReady())
        return 0;

    if (rxToReceive == 0 && txSendLeft == 0) {
        this->onRxCplt = onRxCplt;

        rxReceived = 0;
        rxToReceive = size;

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Master_Receive_DMA(hi2c, address, rx, size);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Master_Receive_IT(hi2c, address, rx, size);
        else {
            result = HAL_I2C_Master_Receive(hi2c, address, rx, size, I2C_TIMOUT);
        }

        if (result == HAL_OK) {
            if (i2cMode == I2C_MODE_POLLING) {
                rxReceived = rxToReceive;
                rxToReceive = 0;
            }

            return 1;
        }
        else {
            rxToReceive = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}


unsigned char I2cInterface::tryWriteTo(unsigned char address, unsigned char regAddress, const unsigned char* message, unsigned short size)
{
    if (!isReady())
        return 0;

    if (txSendLeft == 0) {
        if (size > txSize)
            size = txSize;

        txSendLeft = size;

        memcpy(tx, message, size);

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Mem_Write_DMA(hi2c, address, regAddress, 1, tx, size);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Mem_Write_IT(hi2c, address, regAddress, 1, tx, size);
        else {
            result = HAL_I2C_Mem_Write(hi2c, address, regAddress, 1, tx, size, I2C_TIMOUT);
            txSendLeft = 0;
        }

        if (result == HAL_OK) {
            return 1;
        }
        else {
            txSendLeft = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}

unsigned char I2cInterface::receiveFrom(unsigned char address, unsigned char regAddress, unsigned short size, void (*onRxCplt)())
{
    if (!isReady())
        return 0;

    if (rxToReceive == 0 && txSendLeft == 0) {
        this->onRxCplt = onRxCplt;

        rxReceived = 0;
        rxToReceive = size;

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Mem_Read_DMA(hi2c, address, regAddress, 1, rx, size);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Mem_Read_IT(hi2c, address, regAddress, 1, rx, size);
        else {
            result = HAL_I2C_Mem_Read(hi2c, address, regAddress, 1, rx, size, I2C_TIMOUT);
        }

        if (result == HAL_OK) {
            if (i2cMode == I2C_MODE_POLLING) {
                rxReceived = rxToReceive;
                rxToReceive = 0;
            }

            return 1;
        }
        else {
            rxToReceive = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}

unsigned char I2cInterface::receiveFromTo(unsigned char address, unsigned char regAddress, unsigned char* buf, unsigned short size, void (*onRxCplt)())
{
    if (!isReady())
        return 0;

    if (rxToReceive == 0 && txSendLeft == 0) {
        this->onRxCplt = onRxCplt;

        rxReceived = 0;
        rxToReceive = size;

        HAL_StatusTypeDef result;

        if (i2cMode == I2C_MODE_DMA)
            result = HAL_I2C_Mem_Read_DMA(hi2c, address, regAddress, 1, buf, size);
        else if (i2cMode == EXTI_MODE_INTERRUPT)
            result = HAL_I2C_Mem_Read_IT(hi2c, address, regAddress, 1, buf, size);
        else {
            result = HAL_I2C_Mem_Read(hi2c, address, regAddress, 1, buf, size, I2C_TIMOUT);
        }

        if (result == HAL_OK) {
            if (i2cMode == I2C_MODE_POLLING) {
                rxReceived = rxToReceive;
                rxToReceive = 0;
            }

            return 1;
        }
        else {
            rxToReceive = 0;
            return 0;
        }
    }
    else {
        return 0;
    }
}
