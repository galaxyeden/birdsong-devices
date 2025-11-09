/*
 * birdsong display home screen
 * Copyright (c) 2025 eden ariel and ember ana
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_APP_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG)
#include <birdsong.h>
#else
BUILD_ASSERT(IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_API),
             "no birdsong api available");
#include <birdsong/birdsong_independent_api.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG)

BUILD_ASSERT(!DT_HAS_CHOSEN(zephyr_display), "zephyr,display not chosen");

static lv_obj_t sketchpad*;

static const struct device* display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

extern struct k_msgq display_msgq;

void birdsong_lvgl_handler(struct k_work* work) { lv_task_handler(); };

K_WORK_DEFINE(birdsong_lvgl_work, birdsong_lvgl_handler);

K_THREAD_STACK_DEFINE(birdsong_sketch_stack,
                      CONFIG_BIRDSONG_SKETCH_QUEUE_STACK_SIZE);

int birdsong_display_init(void) {

};

SYS_INIT(birdsong_display_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);