/*
 * birdsong-independent api
 * creates the required api to use birdsong hardware without birdsong
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/sys/util.h>

#define HID_IND_NUM_BIT                  BIT(0)
#define HID_IND_CAPS_BIT                 BIT(1)
#define HID_IND_SCROLL_BIT               BIT(2)
#define HID_IND_COMPOSE_BIT              BIT(3)
#define HID_IND_KANA_BIT                 BIT(4)
#define HID_IND_SHIFT_BIT                BIT(5)

// primary system output based on role for indicator
#define OUTPUT_INDICATOR_BLE_NUMBER_MASK GENMASK(0, 3)
#define OUTPUT_MODE_MASK                 GENMASK(4, 6)
#define SYSTEM_ACTIVE_BIT                BIT(7)

#define OUTPUT_MODE_DISABLED             0x00
#define OUTPUT_MODE_BLE                  0x10
#define OUTPUT_MODE_USB                  0x20
#define OUTPUT_MODE_APP                  0x30

enum birdsong_display_ctrl_cmd {
  BIRDSONG_DISPLAY_UPDATE_INDICATORS,
  BIRDSONG_DISPLAY_GOTO_HOME,
  BIRDSONG_DISPLAY_GOTO_STATUS,
  BIRDSONG_DISPLAY_GOTO_BLANK,
  BIRDSONG_DISPLAY_GOTO_SCREENSAVER,
  BIRDSONG_DISPLAY_GOTO_SLEEP,
  BIRDSONG_DISPLAY_SET_FLICKERFREE,
  BIRDSONG_DISPLAY_SET_STANDARD,
  BIRDSONG_DISPLAY_SET_PWRSAVE,
  BIRDSONG_DISPLAY_MESSAGE_COUNT,
};

struct birdsong_status {
  uint8_t current_layer;
  uint8_t hid_indicator;
  uint8_t output_indicator;
};

struct birdsong_display_message {
  uint8_t command;
};

struct birdsong_display_settings {
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  uint16_t vcom_interval;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
};

int birdsong_send_display_update(enum birdsong_display_ctrl_cmd command);

int birdsong_set_display_vcom(int ms);
