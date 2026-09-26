/*
 * birdsong - musically focused input device firmware
 * settings subsystem
 *
 * Copyright (c) 2026 eden ariel and the birdsong team
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <birdsong/birdsong_independent_api.h>
#include <birdsong/independent_settings.h>

#if IS_ENABLED(DISPLAY_LS0XX_BIRDSONG)
#include <display/ls0xx_birdsong.h>
#endif // IS_ENABLED(DISPLAY_LS0XX_BIRDSONG)

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

LOG_MODULE_DECLARE(skji, CONFIG_LOG_DEFAULT_LEVEL);

extern struct birdsong_display_settings  birds_display_set;
extern struct birdsong_display_settings* birds_disp_set;

static int direct_value_loader(const char* name, size_t len,
                               settings_read_cb read_cb, void* cb_arg,
                               void* param) {
  const char*                    next;
  size_t                         name_len;
  int                            ret;
  struct birdsong_settings_value* one_value =
      (struct birdsong_settings_value*)param;

  name_len = settings_name_next(name, &next);

  if (name_len == 0) {
    if (len == one_value->len) {
      ret = read_cb(cb_arg, one_value->dest, len);
      if (ret >= 0) {
        one_value->fetched = 1;
        return 0;
      };
      return ret;
    }
    return -EINVAL;
  }
  return 0;
};

static int load_value(const char* name, void* dest, size_t len) {
  int                            ret;
  struct birdsong_settings_value val;

  val.fetched = 0;
  val.len     = len;
  val.dest    = dest;

  ret = settings_load_subtree_direct(name, direct_value_loader, (void*)&val);
  if (ret == 0) {
    if (!val.fetched) {
      ret = -ENOENT;
    }
  }
  return ret;
};

static int bird_sketch_save() {
  int ret;
  ret = settings_save_one("birdsong/sketch", &birds_display_set,
                          sizeof(birds_display_set));
  if (ret < 0) {
    LOG_ERR("display settings save failed, err: %d", ret);
  };
  return ret;
};

static int bird_sketch_load() {
  int ret;
  ret = load_value("birdsong/sketch", &birds_display_set,
                             sizeof(birds_display_set));
  if (ret < 0) {
    LOG_ERR("display settings load failed, err: %d", ret);
  };
  return ret;
};

void bird_sketch_save_handler(struct k_work* work) {
  int ret;
  ret = bird_sketch_save();
  if (ret < 0) {
    LOG_ERR("save display settings failed, err: %d", ret);
  };
};

K_WORK_DEFINE(bird_sketch_save_work, bird_sketch_save_handler);

void bird_sketch_save_timer_handler(struct k_timer* dummy) {
  k_work_submit(&bird_sketch_save_work);
}

K_TIMER_DEFINE(bird_sketch_save_time, bird_sketch_save_timer_handler, NULL);

static int birds_ind_settings_init() {
  int ret;
  ret = bird_sketch_load();
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  int vcom = birds_disp_set->vcom_interval;
  if (vcom > 0) {
    vcom = vcom > LS0XX_MAX_VCOM_MSEC ? LS0XX_MAX_VCOM_MSEC : vcom; 
    ret = ls0xx_set_vcom_interval(vcom);
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  return ret;
};

SYS_INIT(birds_ind_settings_init, APPLICATION,
         CONFIG_APPLICATION_INIT_PRIORITY);
