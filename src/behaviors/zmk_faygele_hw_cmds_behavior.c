/*
 * Copyright (c) 2026 eden ariel and ember ana
 * faygele controller hardware commands for zmk
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT zmk_behavior_faygele_hw_cmds

#include <errno.h>

#include <drivers/behavior.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>

#include <birdsong/hw_pwrmgmt.h>
#include <dt-bindings/cq_hw_zmk_cmds.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata no_arg_values[] = {
    {
     .display_name = "ship mode",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = SHIP_CMD,
     },
    {
     .display_name = "hard reset",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = RST_CMD,
     },
    {
     .display_name = "booploader",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = BOOP_CMD,
     },
};

static const struct behavior_parameter_metadata_set no_args_set = {
    .param1_values     = no_arg_values,
    .param1_values_len = ARRAY_SIZE(no_arg_values),
};

static const struct behavior_parameter_metadata_set sets[] = {no_args_set};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(sets),
    .sets     = sets,
};

#endif /*IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)*/

static int on_keymap_binding_pressed(struct zmk_behavior_binding*      binding,
                                     struct zmk_behavior_binding_event event) {
  switch (binding->param1) {
    case SHIP_CMD:
      return birdsong_pwroff();
    case RST_CMD:
      return birdsong_reboop();
    case BOOP_CMD:
      return birdsong_booploader();
    default:
      return -ENOTSUP;
  }
  return -ENOTSUP;
}

static int on_keymap_binding_released(struct zmk_behavior_binding*      binding,
                                      struct zmk_behavior_binding_event event) {
  return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_faygele_hw_cmds_driver_api = {
    .binding_pressed  = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
    .locality         = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif  // IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_faygele_hw_cmds_driver_api);

#endif  // DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
