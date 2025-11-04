/*
 * birdsong dev shell menu headers
 * Copyright (c) 2025 eden ariel and ember ana
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

// define i2c address and registers used for glowy
#define LP5814_I2C_ADDR              0x2c
#define LP5814_CHIP_EN               0x00
#define LP5814_DEV_CONFIG0           0x01
#define LP5814_DEV_CONFIG1           0x02
#define LP5814_DEV_CONFIG2           0x03
#define LP5814_DEV_CONFIG3           0x04
#define LP5814_DEV_CONFIG4           0x05
#define LP5814_ENGINE_CONFIG0        0x06
#define LP5814_ENGINE_CONFIG1        0x07
#define LP5814_ENGINE_CONFIG2        0x08
#define LP5814_ENGINE_CONFIG3        0x09
#define LP5814_ENGINE_CONFIG4        0x0A
#define LP5814_ENGINE_CONFIG5        0x0B
#define LP5814_ENGINE_CONFIG6        0x0C
#define LP5814_SHUTDOWN_CMD          0x0D
#define LP5814_RESET_CMD             0x0E
#define LP5814_UPDATE_CMD            0x0F
#define LP5814_START_CMD             0x10
#define LP5814_STOP_CMD              0x11
#define LP5814_PAUSE_CONTINUE        0x12
#define LP5814_FLAG_CLR              0x13
#define LP5814_OUT0_DC               0x14
#define LP5814_OUT1_DC               0x15
#define LP5814_OUT2_DC               0x16
#define LP5814_OUT3_DC               0x17
#define LP5814_OUT0_MANUAL_PWM       0x18
#define LP5814_OUT1_MANUAL_PWM       0x19
#define LP5814_OUT2_MANUAL_PWM       0x1a
#define LP5814_OUT3_MANUAL_PWM       0x1b
#define LP5814_PATTERN0_PAUSE_TIME   0x1c
#define LP5814_PATTERN0_REPEAT_TIME  0x1d
#define LP5814_PATTERN0_PWM0         0x1e
#define LP5814_PATTERN0_PWM1         0x1f
#define LP5814_PATTERN0_PWM2         0x20
#define LP5814_PATTERN0_PWM3         0x21
#define LP5814_PATTERN0_PWM4         0x22
#define LP5814_PATTERN0_SLOPER_TIME1 0x23
#define LP5814_PATTERN0_SLOPER_TIME2 0x24
#define LP5814_PATTERN1_PAUSE_TIME   0x25
#define LP5814_PATTERN1_REPEAT_TIME  0x26
#define LP5814_PATTERN1_PWM0         0x27
#define LP5814_PATTERN1_PWM1         0x28
#define LP5814_PATTERN1_PWM2         0x29
#define LP5814_PATTERN1_PWM3         0x2a
#define LP5814_PATTERN1_PWM4         0x2b
#define LP5814_PATTERN1_SLOPER_TIME1 0x2c
#define LP5814_PATTERN1_SLOPER_TIME2 0x2d
#define LP5814_PATTERN2_PAUSE_TIME   0x2e
#define LP5814_PATTERN2_REPEAT_TIME  0x2f
#define LP5814_PATTERN2_PWM0         0x30
#define LP5814_PATTERN2_PWM1         0x31
#define LP5814_PATTERN2_PWM2         0x32
#define LP5814_PATTERN2_PWM3         0x33
#define LP5814_PATTERN2_PWM4         0x34
#define LP5814_PATTERN2_SLOPER_TIME1 0x35
#define LP5814_PATTERN2_SLOPER_TIME2 0x36
#define LP5814_PATTERN3_PAUSE_TIME   0x37
#define LP5814_PATTERN3_REPEAT_TIME  0x38
#define LP5814_PATTERN3_PWM0         0x39
#define LP5814_PATTERN3_PWM1         0x3a
#define LP5814_PATTERN3_PWM2         0x3b
#define LP5814_PATTERN3_PWM3         0x3c
#define LP5814_PATTERN3_PWM4         0x3d
#define LP5814_PATTERN3_SLOPER_TIME1 0x3e
#define LP5814_PATTERN3_SLOPER_TIME2 0x3f
#define LP5814_FLAG                  0x40
