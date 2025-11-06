/*
 * birdsong ble passthrough shell
 *
 * based on the concepts used in the Zephyr UART passthrough sample
 * Copyright (c) 2025 eden ariel and ember ana
 * SPDX-License-Identifier: EUPL-1.2
 */

// note, this doesn't work yet and the approach is probably too simplistic to work!

#include <birdsong/ble_passthrough.h>

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/ring_buffer.h>

LOG_MODULE_DECLARE(skji, CONFIG_APP_LOG_LEVEL);

RING_BUF_DECLARE(birdsong_console_rb, BIRDSONG_UART_RING_SIZE);
RING_BUF_DECLARE(birdsong_ble_shell_rb, BIRDSONG_UART_RING_SIZE);

struct birdsong_shell_forwarder console_forwarder = {
    .name        = "zephyr,console",
    .rx_dev      = ZEPHYR_CONSOLE_DEV,
    .tx_dev      = BLE_UART_DEV,
    .rx_ring     = &birdsong_console_rb,
    .rx_error    = false,
    .rx_overflow = false,
};

struct birdsong_shell_forwarder ble_forwarder = {
    .name        = "birdsong ble shell",
    .rx_dev      = BLE_UART_DEV,
    .tx_dev      = ZEPHYR_CONSOLE_DEV,
    .rx_ring     = &birdsong_ble_shell_rb,
    .rx_error    = false,
    .rx_overflow = false,
};

static void uart_callback(const struct device* dev, void* ctx) {
  struct birdsong_shell_forwarder* forwarder =
      (struct birdsong_shell_forwarder*)ctx;
  int      ret;
  uint8_t* buf;
  uint32_t len;
  while (uart_irq_update(forwarder->rx_dev) > 0) {
    ret = uart_irq_rx_ready(forwarder->rx_dev);
    if (ret < 0) {
      forwarder->rx_error = true;
      LOG_WRN("uart error, err %d", ret);
    };
    if (ret <= 0) {
      break;
    };
    len = ring_buf_put_claim(forwarder->rx_ring, &buf, BIRDSONG_UART_RING_SIZE);
    if (len == 0) {
      uart_irq_rx_disable(forwarder->rx_dev);
      forwarder->rx_overflow = true;
      LOG_WRN("uart fowarder ring buffer overflow");
      break;
    };
    ret = uart_fifo_read(forwarder->rx_dev, buf, len);
    if (ret < 0) {
      forwarder->rx_error = true;
      LOG_WRN("uart buffer read error, err %d", ret);
    }
    if (ret <= 0) {
      break;
    };
    len = ret;
    ret = ring_buf_put_finish(forwarder->rx_ring, len);
    if (ret != 0) {
      forwarder->rx_error = true;
      LOG_WRN("error in uart forwarder, err %d", ret);
      break;
    };
    passthrough(forwarder);
  };
};

static void passthrough(struct birdsong_shell_forwarder* forwarder) {
  int      ret;
  uint8_t* buf;
  uint32_t len;

  if (forwarder->rx_error) {
    LOG_ERR("error in shell passthrough, clearing...");
    forwarder->rx_error = false;
  };
  if (forwarder->rx_overflow) {
    LOG_ERR("error in shell passthrough, clearing...");
    forwarder->rx_overflow = false;
  };
  len = ring_buf_get_claim(forwarder->rx_ring, &buf, BIRDSONG_UART_RING_SIZE);
  if (len == 0) {
    uart_irq_rx_enable(forwarder->rx_dev);
    return;
  };
  ret = uart_fifo_fill(forwarder->tx_dev, buf, len);
  if (ret < 0) {
    LOG_ERR("uart forwarder error on %s, err %d", forwarder->name, ret);
  };
  len = ret;
  ret = ring_buf_get_finish(forwarder->rx_ring, len);
  if (ret < 0) {
    LOG_ERR("uart forwarder error on %s, err %d", forwarder->name, ret);
  };
};

static int ble_shell_passthrough_init(void) {
  uart_irq_callback_user_data_set(console_forwarder.rx_dev, uart_callback,
                                  (void*)&console_forwarder);
  uart_irq_callback_user_data_set(ble_forwarder.rx_dev, uart_callback,
                                  (void*)&ble_forwarder);
  return 0;
};

SYS_INIT(ble_shell_passthrough_init, APPLICATION,
         CONFIG_BIRDSONG_SHELL_INIT_PRI);
