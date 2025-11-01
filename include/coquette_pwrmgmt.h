/*
 * Copyright (c) 2025 eden ariel and ember ana
 * coquette power management
 * zmk integration
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include <zephyr/drivers/sensor.h>

int mv_to_lion_percent(int mv);
int cq_pwroff(void);
int cq_reboop(void);
// int cq_booploader(void);

enum birdsong_pwr_indicator {
  BATTERY_EMPTY,
  BATTERY_1_4,
  BATTERY_2_4,
  BATTERY_3_4,
  BATTERY_4_4,
  CONNECTED_CHARGING,
  CONNECTED_CHARGED,
  BATTERY_ERROR,
  PWR_INDICATOR_COUNT,
};

struct cq_pwr_stats {
  uint64_t                    last_bas_update;
  enum birdsong_pwr_indicator indicator;
  struct sensor_value         bat_voltage;
  uint64_t                    mv;
  uint8_t                     bat_percent;
  bool                        pg;
};

int birdsong_pwrmgmt_start_bas(void);