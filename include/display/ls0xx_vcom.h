/*
 * Copyright (c) 2020 Rohit Gujarathi
 * Copyright (c) 2025 eden ariel
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */
// clang-format Language: C

/* Supports LS012B7DD01, LS013B7DH03, LS013B7DH05
 * LS027B7DH01A, LS032B7DD02, LS044Q7DH01
 */

/* Note:
 * -> high/1 means white, low/0 means black
 * -> Display expects LSB first
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/kernel.h>

#define LS0XX_PANEL_WIDTH  DT_INST_PROP(0, width)
#define LS0XX_PANEL_HEIGHT DT_INST_PROP(0, height)

#define LS0XX_PIXELS_PER_BYTE 8U
/* Adding 2 for the line number and dummy byte
 * line_buf format for each row.
 * +-------------------+-------------------+----------------+
 * | line num (8 bits) | data (WIDTH bits) | dummy (8 bits) |
 * +-------------------+-------------------+----------------+
 */
#define LS0XX_BYTES_PER_LINE  ((LS0XX_PANEL_WIDTH / LS0XX_PIXELS_PER_BYTE) + 2)

#define LS0XX_BIT_WRITECMD              0x01
#define LS0XX_BIT_VCOM                  0x02
#define LS0XX_BIT_CLEAR                 0x04
#define LS0XX_VCOM_PRI                  CONFIG_LS0XX_VCOM_THREAD_PRIO

/* These timings are based on:
 * - Allowing a max of one second for VCOM inversion
 * which is recommended in some Zephyr documentation, though Sharp does note
 * more frequent values in places.
 * - A view that 1 frame dropped at 10fps is more than any reasonable wait
 * - Testing which showed some delay before releasing the bus semaphore is
 * needed to prevent all cases of corruption. Four ticks proved sufficient
 * in testing.
 */
#define LS0XX_MAX_VCOM_MSEC             1000
#define LS0XX_MAX_BUS_WAIT_MSEC         100
#define LS0XX_BUS_RETURN_DELAY_TICKS    4

struct ls0xx_data {
	bool vcom_state;
};

#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
struct ls0xx_birdsong {
	uint16_t vcom_int_app;
};
#endif // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
