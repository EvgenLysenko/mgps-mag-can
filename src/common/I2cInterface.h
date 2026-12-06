#ifndef __I2C_INTERFACE_H__
#define __I2C_INTERFACE_H__

#include "i2c.h"

#define I2C_INTERFACE_COUNT 2

class I2cInterface
{
public:
    enum I2C_MODE {
        I2C_MODE_DMA,
        I2C_MODE_IT,
        I2C_MODE_POLLING,
    };

    I2cInterface(I2C_HandleTypeDef* hi2c, I2C_MODE i2cMode, unsigned char* tx, unsigned short txSize, unsigned char* rx, unsigned short rxSize);

protected:
    I2C_HandleTypeDef* const hi2c;
    I2C_MODE i2cMode;
    unsigned char* const tx;
    unsigned char* const rx;
    const unsigned short txSize;
    const unsigned short rxSize;

    unsigned short txSendLeft = 0;
    unsigned short rxToReceive = 0;
    unsigned short rxReceived = 0;

    uint32_t errorCode = 0;

    static I2cInterface* i2cInterfaces[I2C_INTERFACE_COUNT];

public:
    static void registerI2cInterface(I2cInterface* i2cInterface);
    static I2cInterface* getI2cInterface(I2C_HandleTypeDef* hi2c);

    bool isReady() const { return HAL_I2C_GetState(hi2c) == HAL_I2C_STATE_READY; }

    unsigned char tryWrite(unsigned char address, const unsigned char* message, unsigned short size);
    unsigned char tryWrite(unsigned char address, unsigned char message) { return tryWrite(address, &message, 1); }

    unsigned char tryRead(unsigned char address, unsigned short size, void (*onRxCplt)() = 0);
    unsigned char tryRead8(unsigned char address, void (*onRxCplt)() = 0) { return tryRead(address, 1, onRxCplt); }

    unsigned char tryWriteTo8(unsigned char address, unsigned char regAddress, unsigned char message);
    unsigned char tryWriteTo16(unsigned char address, unsigned char regAddress, unsigned short message);
    unsigned char tryWriteTo(unsigned char address, unsigned char regAddress, const unsigned char* message, unsigned short size);

    unsigned char receiveFrom(unsigned char address, unsigned char regAddress, unsigned short size, void (*onRxCplt)() = 0);
    unsigned char receiveFromTo(unsigned char address, unsigned char regAddress, unsigned char* buf, unsigned short size, void (*onRxCplt)() = 0);

    const unsigned char* getRx() const { return rx; }
    unsigned short getRxLength() const { return rxReceived; }

    unsigned char isReadyToSend() const { return isReady() && txSendLeft == 0 && rxToReceive == 0; }
    unsigned char isReceived() const { return isReady() && (rxReceived && rxToReceive == 0); }

    unsigned char getU8() const { return *rx; }
    unsigned short getU16() const { return rx[1] | (((unsigned short)rx[0]) << 8); }

public:
    void (*onRxCplt)() = 0;

    void onMasterTxCpltCallback() {
        txSendLeft = 0;
    }

    void onMasterRxCpltCallback() {
        rxReceived = rxToReceive;
        rxToReceive = 0;

        if (onRxCplt)
            onRxCplt();
    }

    void onMemTxCpltCallback() {
        txSendLeft = 0;
    }

    void onMemRxCpltCallback() {
        rxReceived = rxToReceive;
        rxToReceive = 0;

        if (onRxCplt)
            onRxCplt();
    }

    void onErrorCallback() {
        //txSendLeft = 0;
        //rxToReceive = 0;
        errorCode = hi2c->ErrorCode;
    }

    bool isError() const { return hi2c->ErrorCode != HAL_I2C_ERROR_NONE; }
    void resetError() {
        txSendLeft = 0;
        rxToReceive = 0;
        errorCode = 0;
    }
};

#endif
