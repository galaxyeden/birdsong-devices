/*
 * birdsong-independent api
 * creates the required api to use birdsong hardware without birdsong
 *
 * Copyright (c) 2026 eden ariel and ember ana
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#include <birdsong/birdsong_independent_api.h>
#include <birdsong/independent_settings.h>
#if IS_ENABLED(DISPLAY_LS0XX_BIRDSONG)
#include <display/ls0xx_birdsong.h>
#endif // IS_ENABLED(DISPLAY_LS0XX_BIRDSONG)

LOG_MODULE_REGISTER(skji, CONFIG_LOG_DEFAULT_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_SETTINGS)
extern struct k_timer bird_sketch_save_time;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_SETTINGS)

struct birdsong_display_settings birds_display_set = {
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
    .vcom_interval = 0,
#endif // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
};

struct birdsong_display_settings* birds_disp_set = &birds_display_set;

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
K_MSGQ_DEFINE(display_msgq, sizeof(struct birdsong_display_message), 10, 1);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)

int birdsong_send_display_update(enum birdsong_display_ctrl_cmd command) {
#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
  int                             ret;
  struct birdsong_display_message dispmsg = {
      .command = (uint8_t)command,
  };
  ret = k_msgq_put(&display_msgq, &dispmsg, K_NO_WAIT);
  if (ret < 0) {
    return ret;
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
  return -ENOTSUP;
};

int birdsong_set_display_vcom(int ms) {
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  int vcom = ms > LS0XX_MAX_VCOM_MSEC ? LS0XX_MAX_VCOM_MSEC : ms <= 0 ? 1 : ms;
  int ret;
  ret = ls0xx_set_vcom_interval(vcom);
  birds_disp_set->vcom_interval = vcom;
#if IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_SETTINGS)
  k_timer_start(&bird_sketch_save_time, K_MSEC(36000), K_NO_WAIT);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_SETTINGS)
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  return -ENOTSUP;
};
