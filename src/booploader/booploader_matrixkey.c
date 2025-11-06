/*
 * birdsong mcuboot matrix key - designed for coquette
 * this file turns on power to read the button
 * push the button, you know you want to!
 *
 * Copyright (c) 2025 eden ariel and ember ana
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

static const struct gpio_dt_spec dfukeydrive =
    GPIO_DT_SPEC_GET(DT_ALIAS(drive13), gpios);

int dfukeydrive_on() {
  int ret;
  if (!gpio_is_ready_dt(&dfukeydrive)) {
    return -ENODEV;
  };
  ret = gpio_pin_configure_dt(&dfukeydrive, GPIO_OUTPUT_ACTIVE);
  if (ret < 0) {
    return ret;
  };
  return 0;
};

SYS_INIT(dfukeydrive_on, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
