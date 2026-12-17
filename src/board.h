#ifndef __BOARD_H__
#define __BOARD_H__

#include "main.h"
#include "common/_useful_gpio.h"

extern const char appName[];
extern const char appVersionStr[];
extern const uint16_t appVersionStrLength;

#define MAGS_HI2C hi2c1
#define DISPLAY_HI2C hi2c2
#define MAGS_CAN hcan

//#define LED     C, 13, L
#ifdef MGPS_CAN_MASTER
#define LED     B, 2, H
#else
#define LED     C, 13, L
#endif

#endif//__BOARD_H__
