#ifndef __RM3100_H__
#define __RM3100_H__

#define RM3100_ADDRESS_A                0x20
#define RM3100_ADDRESS_B                0x21

#define RM3100_POLL                     0x00 // Polls for a Single Measurement
#define RM3100_CMM                      0x01 // Polls for a Single Measurement
#define RM3100_CCX                      0x04 // Cycle Count Register – X Axis
#define RM3100_CCY                      0x06 // Cycle Count Register – Y Axis
#define RM3100_CCZ                      0x08 // Cycle Count Register – Z Axis
#define RM3100_TMRC                     0x0B // Sets Continuous Measurement Mode Data Rate
#define RM3100_MX                       0x24 // Measurement Results – X Axis
#define RM3100_MY                       0x27 // Measurement Results – Y Axis
#define RM3100_MZ                       0x2A // Measurement Results – Z Axis
#define RM3100_MX_READ                  0xA4 // Measurement Results – X Axis
#define RM3100_MY_READ                  0xA7 // Measurement Results – Y Axis
#define RM3100_MZ_READ                  0xAA // Measurement Results – Z Axis
#define RM3100_BIST                     0x33 // Built-In Self Test
#define RM3100_STATUS                   0x34 // Status of DRDY
#define RM3100_HSHAKE                   0x34 // Handshake Register
#define RM3100_REVID                    0x36 // MagI2C Revision Identification

#define RM3100_STATUS_DRDY_READY        0x80
#define RM3100_POLL_X                   0x10
#define RM3100_POLL_Y                   0x20
#define RM3100_POLL_Z                   0x40

#endif
