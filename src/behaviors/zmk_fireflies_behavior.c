/*
 * Copyright (c) 2026 eden ariel and ember ana
 * coquette fireflies lighting system
 * zmk integration
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT zmk_behavior_fireflies

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <drivers/behavior.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/util.h>

#include <zmk/activity.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/usb.h>
