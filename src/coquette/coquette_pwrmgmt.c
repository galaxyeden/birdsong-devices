/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong power management
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <nrfx_clock.h>

#include <charger/bq25186.h>
#include <zephyr/bluetooth/services/bas.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/class/usbd_hid.h>
#include <zephyr/usb/usbd.h>

#include <birdbat_widget.h>
#include <coquette_pwrmgmt.h>

LOG_MODULE_REGISTER(skji, CONFIG_APP_LOG_LEVEL);

#if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
static const struct device* const chgdev = DEVICE_DT_GET(DT_NODELABEL(bq25186));
static const struct device*       chgi2c =
    DEVICE_DT_GET(DT_PARENT(DT_NODELABEL(bq25186)));
extern struct bq25186_device_status* chg_stat;
#elif DT_HAS_CHOSEN(skji_charger)
static const struct device* const chgdev = DT_CHOSEN(skji_charger);
#else
static const struct device* const cqbtns = DEVICE_DT_GET(DT_NODELABEL(buttons));
#endif  // DT_NODE_EXISTS(DT_NODELABEL(bq25186))

#if DT_HAS_CHOSEN(skji_battery)
static const struct device* const skji_battery =
    DEVICE_DT_GET(DT_CHOSEN(skji_battery));
#endif  // DT_HAS_CHOSEN(skji_battery)

struct cq_pwr_stats cq_pwr_stats = {
    .last_bas_update = 0,
    .indicator       = BATTERY_EMPTY,
    .bat_percent     = 0,
    .mv              = 0,
    .pg              = false,
};
struct cq_pwr_stats* cq_pwr = &cq_pwr_stats;

int mv_to_lion_percent(int mv) {
  // Simple approximation of a battery fully charged at 4.14V and empty at 3V
  int purr;
  if (mv >= 4136) {
    purr = 100;
  } else if (mv >= 3920) {
    purr = mv * 9 / 99 - 276;
  } else if (mv >= 3650) {
    purr = mv * 22 / 99 - 791;
  } else if (mv <= 3006) {
    purr = 0;
  } else {
    purr = mv * 3 / 98 - 92;
  };
  purr = purr > 100 ? 100 : (purr < 0 ? 0 : purr);
  return purr;
};

int cq_pwroff() {
#if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  k_sleep(K_MSEC(4));
  i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  int ret;
  ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                            BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x40);
  if (ret < 0) {
    return ret;
  }
  return 0;
#endif  // #if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  return -ENOTSUP;
};

int cq_reboop() {
#if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  k_sleep(K_MSEC(4));
  i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  int ret;
  ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                            BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x60);
  if (ret < 0) {
    return ret;
  }
  return 0;
#endif  // #if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  return -ENOTSUP;
};

// int cq_booploader() {
//   return -ENOTSUP;
// }

void cq_update_bas_handler(struct k_work* work) {
  int ret;

  cq_pwr->last_bas_update = k_uptime_get();
#if DT_HAS_CHOSEN(skji_charger)
#endif  // DT_HAS_CHOSEN(skji_charger)
#if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT0,
                          &chg_stat->last_int_stat0);
  if (ret < 0) {
    LOG_ERR("unable to read stat0, err: %d", ret);
  };
  if ((chg_stat->last_int_stat0 & BQ25186_STAT0_VIN_PGOOD_STAT) == 0x00) {
    chg_stat->pg = false;
  } else {
    chg_stat->pg = true;
  };
  cq_pwr->pg  = chg_stat->pg;
  uint8_t chg = (chg_stat->last_int_stat0 & BQ25186_STAT0_CHG_STAT_MASK) >> 5;
  if (chg == BQ25186_STAT0_CHG_STAT_NOT_CHARGING) {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
  } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_CURRENT && cq_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_CURRENT);
    cq_pwr->indicator = CONNECTED_CHARGING;
  } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_VOLTAGE && cq_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_VOLTAGE);
    cq_pwr->indicator = CONNECTED_CHARGING;
  } else if (chg == BQ25186_STAT0_CHG_STAT_DONE && cq_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_INACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
    cq_pwr->indicator = CONNECTED_CHARGED;
  } else {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
  };
#endif  // DT_NODE_EXISTS(DT_NODELABEL(bq25186))
  if (cq_pwr->pg) {
    bt_bas_bls_set_wired_external_power_source(
        BT_BAS_BLS_WIRED_POWER_CONNECTED);
  } else {
    bt_bas_bls_set_wired_external_power_source(
        BT_BAS_BLS_WIRED_POWER_NOT_CONNECTED);
  };
#if DT_HAS_CHOSEN(skji_battery)
  ret = sensor_sample_fetch(skji_battery);
  if (ret < 0) {
    LOG_ERR("failed to sample battery sensor %d", ret);
  };
  ret = sensor_channel_get(skji_battery, SENSOR_CHAN_VOLTAGE,
                           &cq_pwr->bat_voltage);
  if (ret < 0) {
    LOG_ERR("failed to get battery voltage %d", ret);
  };
  ret                 = bt_bas_get_battery_level();
  cq_pwr->mv          = sensor_value_to_milli(&cq_pwr->bat_voltage);
  cq_pwr->bat_percent = mv_to_lion_percent(cq_pwr->mv);
  if (ret != cq_pwr->bat_percent) {
    bt_bas_set_battery_level(cq_pwr->bat_percent);
  };
  if (cq_pwr->bat_percent > 90 && !cq_pwr->pg) {
    cq_pwr->indicator = BATTERY_4_4;
  } else if (cq_pwr->bat_percent > 69 && !cq_pwr->pg) {
    cq_pwr->indicator = BATTERY_3_4;
  } else if (cq_pwr->bat_percent > 36 && !cq_pwr->pg) {
    cq_pwr->indicator = BATTERY_2_4;
  } else if (cq_pwr->bat_percent > 18 && !cq_pwr->pg) {
    cq_pwr->indicator = BATTERY_1_4;
  } else if (!cq_pwr->pg) {
    cq_pwr->indicator = BATTERY_EMPTY;
  };
#endif  // DT_HAS_CHOSEN(skji_battery)
#if IS_ENABLED(CONFIG_COQUETTE_BAT_WIDGET)
  birdbat_update_icon_callback();
#endif  // IS_ENABLED(CONFIG_COQUETTE_BAT_WIDGET)
};

K_WORK_DEFINE(cq_update_bas, cq_update_bas_handler);

void birdbat_checkin_handler(struct k_timer* dummy) {
  k_work_submit(&cq_update_bas);
};

K_TIMER_DEFINE(birdbat_checkin, birdbat_checkin_handler, NULL);

static void cq_pwr_callback(struct input_event* evt, void* user_data) {
  int ret;
  ARG_UNUSED(user_data);
  switch (evt->code) {
    case INPUT_KEY_SLEEP:
      if (evt->value) {
        ret = cq_pwroff();
        if (ret < 0) {
          LOG_ERR("power off failed");
        };
      };
      break;
    case INPUT_KEY_COFFEE:
      if (evt->value) {
        ret = cq_reboop();
        if (ret < 0) {
          LOG_ERR("reboop failed");
        };
      };
      break;
    case INPUT_KEY_SYSRQ:
      if (evt->value) {
        k_work_submit(&cq_update_bas);
      }
      break;
    default:
      LOG_INF("unsupported input event for cq power management");
      break;
  };
};

#if DT_NODE_EXISTS(DT_NODELABEL(bq25186))
INPUT_CALLBACK_DEFINE(chgdev, cq_pwr_callback, NULL);
#else
INPUT_CALLBACK_DEFINE(cqbtns, cq_pwr_callback, NULL);
#endif  // DT_NODE_EXISTS(DT_NODELABEL(bq25186))

static int birdsong_pwrmgmt_init(void) {
#if DT_HAS_CHOSEN(skji_battery)
  if (!device_is_ready(skji_battery)) {
    LOG_ERR("battery voltage divider is not ready");
  };
#endif  // DT_HAS_CHOSEN(skji_battery)
  k_timer_start(&birdbat_checkin, K_SECONDS(1), K_SECONDS(18));
  return 0;
};

SYS_INIT(birdsong_pwrmgmt_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);