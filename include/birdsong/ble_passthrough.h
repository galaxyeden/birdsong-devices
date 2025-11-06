/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong ble passthrough shell headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define ZEPHYR_CONSOLE_DEV      DEVICE_DT_GET(DT_CHOSEN(zephyr_console))
#define BLE_UART_DEV            DEVICE_DT_GET(DT_CHOSEN(skji_birdsong_ble_shell))
#define BIRDSONG_UART_RING_SIZE 64

struct birdsong_shell_forwarder {
  const uint8_t* const name;
  const struct device* rx_dev;
  const struct device* tx_dev;
  struct ring_buf*     rx_ring;
  bool                 rx_error;
  bool                 rx_overflow;
};

static void passthrough(struct birdsong_shell_forwarder* forwarder);