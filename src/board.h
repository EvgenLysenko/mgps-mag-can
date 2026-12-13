#ifndef __BOARD_H__
#define __BOARD_H__

#include "main.h"
#include "common/_useful_gpio.h"

extern const char appName[];
extern const char appVersionStr[];
extern const uint16_t appVersionStrLength;

#define MAGS_HI2C hi2c1
#define DISPLAY_HI2C hi2c2

//#define LED     C, 13, L
#define LED     B, 2, L

#endif//__BOARD_H__
