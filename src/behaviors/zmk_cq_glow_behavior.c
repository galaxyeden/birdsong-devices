/*
 * Copyright (c) 2025 eden ariel and ember ana
 * coquette fireflies lighting system
 * zmk integration
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT zmk_behavior_cq_glow

#include <drivers/behavior.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/settings/settings.h>

#include <zmk/activity.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#include <zmk/workqueue.h>

#include <dt-bindings/cq_glow_zmk_cmds.h>
#include <coquette/zmk_cq_glow_behavior.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct cq_glow_state glow_state = {
    .en  = false,
    .bri = CQ_GLOW_DEF_BRI,
};

struct cq_glow_state* glow_st = &glow_state;

#if DT_NODE_EXISTS(DT_ALIAS(ffglow))
static const struct device* cqglow = DEVICE_DT_GET(DT_ALIAS(ffglow));
#elif DT_HAS_COMPAT_STATUS_OKAY(ti_lp5814)
static const struct device* cqglow =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_lp5814));
#elif DT_HAS_COMPAT_STATUS_OKAY(ti_lp5012)
// faygele: four RGB modules, which need a color set as well as a brightness
#define CQ_GLOW_RGB 1
static const struct device* cqglow =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_lp5012));
static const uint8_t glow_color[] = {0xFF, 0xCC, 0x00};
#else
#error "coquette glow commands require a compatible lp5814 or lp5012 driver"
#endif  // DT_NODE_EXISTS(DT_ALIAS(ffglow))

// The RGB controller may not support runtime PM, so its LEDs are explicitly switched off.
static void cq_glow_lights_out(void) {
#if defined(CQ_GLOW_RGB)
  for (int i = 0; i < 4; i++) {
    int ret = led_off(cqglow, i);
    if (ret < 0) {
      LOG_ERR("led off failed, err: %d", ret);
    };
  };
#endif  // defined(CQ_GLOW_RGB)
  pm_device_runtime_put(cqglow);
}

int direct_loader_immediate_value(const char* name, size_t len,
                                  settings_read_cb read_cb, void* cb_arg,
                                  void* param) {
  const char*                    next;
  size_t                         name_len;
  int                            ret;
  struct direct_immediate_value* one_value =
      (struct direct_immediate_value*)param;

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
}

int load_immediate_value(const char* name, void* dest, size_t len) {
  int                           ret;
  struct direct_immediate_value dov;

  dov.fetched = 0;
  dov.len     = len;
  dov.dest    = dest;

  ret = settings_load_subtree_direct(name, direct_loader_immediate_value,
                                     (void*)&dov);
  if (ret == 0) {
    if (!dov.fetched) {
      ret = -ENOENT;
    }
  }
  return ret;
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata no_arg_values[] = {
    {
     .display_name = "glow on",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = ON_CMD,
     },
    {
     .display_name = "glow off",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = OFF_CMD,
     },
    {
     .display_name = "glow toggle",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = TOG_CMD,
     },
};

static const struct behavior_parameter_value_metadata one_arg_p1_values[] = {
    {
     .display_name = "relative brightness",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = BRI_REL_CMD,
     },
    {
     .display_name = "absolute brightness",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = BRI_ABS_CMD,
     },
};

static const struct behavior_parameter_value_metadata one_arg_p2_values[] = {
    {
     .display_name = "relative brightness value",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_RANGE,
     .range =
     {
     .min = 0,
     .max = 20,
     }, },
    {
     .display_name = "absolute brightness value",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_RANGE,
     .range =
     {
     .min = 0,
     .max = 100,
     }, },
};

static const struct behavior_parameter_metadata_set no_args_set = {
    .param1_values     = no_arg_values,
    .param1_values_len = ARRAY_SIZE(no_arg_values),
};

static const struct behavior_parameter_metadata_set one_args_set = {
    .param1_values     = one_arg_p1_values,
    .param1_values_len = ARRAY_SIZE(one_arg_p1_values),
    .param2_values     = one_arg_p2_values,
    .param2_values_len = ARRAY_SIZE(one_arg_p2_values),
};

static const struct behavior_parameter_metadata_set sets[] = {no_args_set,
                                                              one_args_set};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(sets),
    .sets     = sets,
};

#endif /*IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)*/

int cq_glow_save() {
  int ret;
  ret = settings_save_one("skji/cqglow", &glow_state, sizeof(glow_state));
  if (ret < 0) {
    LOG_ERR("save glow failed, err: %d", ret);
  };
  return ret;
};

int cq_glow_read() {
  int ret;
  ret = load_immediate_value("skji/cqglow", &glow_state, sizeof(glow_state));
  if (ret < 0) {
    LOG_ERR("read glow failed, err: %d", ret);
  };
  return ret;
};

void cq_glow_save_handler(struct k_work* work) {
  int ret;
  ret = cq_glow_save();
  if (ret < 0) {
    LOG_ERR("save glow function failed, err: %d", ret);
  };
};

K_WORK_DEFINE(glow_save_work, cq_glow_save_handler);

void cq_glow_save_timer_handler(struct k_timer* dummy) {
  k_work_submit(&glow_save_work);
}

K_TIMER_DEFINE(glow_save_time, cq_glow_save_timer_handler, NULL);

int cq_glow_set_bri(uint8_t bri) {
  int ret;
  if (bri <= 0x0) {
    cq_glow_lights_out();
    return 0;
  } else {
      if (pm_device_runtime_usage(cqglow) < 1) {
        pm_device_runtime_get(cqglow);
      };
    for (int i = 0; i < 4; i++) {
#if defined(CQ_GLOW_RGB)
      ret = led_set_color(cqglow, i, ARRAY_SIZE(glow_color), glow_color);
      if (ret < 0) {
        LOG_ERR("set color failed, err: %d", ret);
      };
#endif  // defined(CQ_GLOW_RGB)
      ret = led_set_brightness(cqglow, i, bri);
      if (ret < 0) {
        LOG_ERR("set brightness failed, err: %d", ret);
      };
    };
  };
  return 0;
};

int cq_glow_on() {
  int ret;
  glow_st->en = true;
  ret         = cq_glow_set_bri(glow_st->bri);
  k_timer_start(&glow_save_time, K_MSEC(18000), K_NO_WAIT);
  return ret;
};

int cq_glow_off() {
  glow_st->en = false;
  cq_glow_lights_out();
  k_timer_start(&glow_save_time, K_MSEC(18000), K_NO_WAIT);
  return 0;
};

int cq_glow_enable_tog() {
  int ret = 0;
  if (glow_st->en == false) {
    ret = cq_glow_on();
    return ret;
  };
  ret = cq_glow_off();
  return ret;
};

int cq_glow_rel_bri(int delta) {
  int ret;
  int curr     = glow_st->bri;
  int new      = curr + delta;
  int set      = new <= 0 ? 0 : (new >= 100 ? 100 : new);
  glow_st->bri = (uint8_t)set;
  k_timer_start(&glow_save_time, K_MSEC(18000), K_NO_WAIT);
  if (glow_st->en == true) {
    ret = cq_glow_set_bri(glow_st->bri);
    return ret;
  };
  return 0;
};

int cq_glow_abs_bri(int abs) {
  int ret;
  int set      = abs <= 0 ? 0 : (abs >= 100 ? 100 : abs);
  glow_st->bri = (uint8_t)set;
  k_timer_start(&glow_save_time, K_MSEC(18000), K_NO_WAIT);
  if (glow_st->en == true) {
    ret = cq_glow_set_bri(glow_st->bri);
    return ret;
  };
  return 0;
};

static int cq_glow_init() {
  int ret;
  ret = cq_glow_read();
  if (glow_st->en == true) {
    ret = cq_glow_on();
  }
  return ret;
};

static int on_keymap_binding_pressed(struct zmk_behavior_binding*      binding,
                                     struct zmk_behavior_binding_event event) {
  switch (binding->param1) {
    case ON_CMD:
      return cq_glow_on();
    case OFF_CMD:
      return cq_glow_off();
    case TOG_CMD:
      return cq_glow_enable_tog();
    case BRI_REL_CMD:
      return cq_glow_rel_bri(binding->param2);
    case BRI_ABS_CMD:
      return cq_glow_abs_bri(binding->param2);
    default:
      return -ENOTSUP;
  }
  return -ENOTSUP;
}

static int on_keymap_binding_released(struct zmk_behavior_binding*      binding,
                                      struct zmk_behavior_binding_event event) {
  return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_cq_glow_driver_api = {
    .binding_pressed  = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
    .locality         = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif  // IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_cq_glow_driver_api);

SYS_INIT(cq_glow_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif  // DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
