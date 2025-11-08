/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong display zmk listener
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/birdsong_display_zmk.h>

#include <lvgl.h>

#include <zephyr/kernel.h>

struct birdsong_status birdsong_status = {
  .current_layer = 0,
  .output_indicator = 0,
};
struct birdsong_status* birds_status = &birdsong_status;