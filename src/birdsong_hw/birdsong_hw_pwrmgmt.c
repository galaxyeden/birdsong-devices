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
#include <zephyr/retention/bootmode.h>
#include <zephyr/retention/retention.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/class/usbd_hid.h>
#include <zephyr/usb/usbd.h>

#include <birdbat_widget.h>
#include <birdsong_hw_pwrmgmt.h>

LOG_MODULE_REGISTER(skji, CONFIG_APP_LOG_LEVEL);

#if DT_HAS_CHOSEN(skji_charger)
#if DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
static const struct device* const chgdev =
    DEVICE_DT_GET(DT_CHOSEN(skji_charger));
#if DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186)
static const struct device* chgi2c =
    DEVICE_DT_GET(DT_PARENT(DT_CHOSEN(skji_charger)));
#define CHARGER_IS_BQ25186 true
extern struct bq25186_device_status* chg_stat;
#endif  // DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186)
#endif  // DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
#else
static const struct device* const cqbtns = DEVICE_DT_GET(DT_NODELABEL(buttons));
#endif  // DT_HAS_CHOSEN(skji_charger)

#if DT_HAS_CHOSEN(skji_battery)
static const struct device* const skji_battery =
    DEVICE_DT_GET(DT_CHOSEN(skji_battery));
#endif  // DT_HAS_CHOSEN(skji_battery)

struct birdsong_pwr_stats birdsong_pwr_stats = {
    .last_bas_update = 0,
    .indicator       = BATTERY_EMPTY,
    .bat_percent     = 0,
    .mv              = 0,
    .pg              = false,
};
struct birdsong_pwr_stats* bird_pwr = &birdsong_pwr_stats;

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

static int birdsong_update_battery() {
#if DT_HAS_CHOSEN(skji_battery)
  int ret;
  ret = sensor_sample_fetch(skji_battery);
  if (ret < 0) {
    LOG_ERR("failed to sample battery sensor %d", ret);
  };
  ret = sensor_channel_get(skji_battery, SENSOR_CHAN_VOLTAGE,
                           &bird_pwr->bat_voltage);
  if (ret < 0) {
    LOG_ERR("failed to get battery voltage %d", ret);
  };
  ret                   = bt_bas_get_battery_level();
  bird_pwr->mv          = sensor_value_to_milli(&bird_pwr->bat_voltage);
  bird_pwr->bat_percent = mv_to_lion_percent(bird_pwr->mv);
  if (ret != bird_pwr->bat_percent) {
    bt_bas_set_battery_level(bird_pwr->bat_percent);
  };
  if (bird_pwr->bat_percent > 90 && !bird_pwr->pg) {
    bird_pwr->indicator = BATTERY_4_4;
  } else if (bird_pwr->bat_percent > 69 && !bird_pwr->pg) {
    bird_pwr->indicator = BATTERY_3_4;
  } else if (bird_pwr->bat_percent > 36 && !bird_pwr->pg) {
    bird_pwr->indicator = BATTERY_2_4;
  } else if (bird_pwr->bat_percent > 18 && !bird_pwr->pg) {
    bird_pwr->indicator = BATTERY_1_4;
  } else if (!bird_pwr->pg) {
    bird_pwr->indicator = BATTERY_EMPTY;
  };
  return 0;
#endif  // DT_HAS_CHOSEN(skji_battery)
  return -ENOTSUP;
};

int birdsong_get_battery_mv() {
  int ret;
  ret = birdsong_update_battery();
  if (ret < 0) {
    return -ENOTSUP;
  };
  return bird_pwr->mv;
};

int birdsong_get_battery_percent() {
  int ret;
  ret = birdsong_update_battery();
  if (ret < 0) {
    return -ENOTSUP;
  };
  return bird_pwr->bat_percent;
};

int birdsong_pwroff() {
#if CHARGER_IS_BQ25186
  k_sleep(K_MSEC(4));
  i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  int ret;
  ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                            BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x40);
  if (ret < 0) {
    return ret;
  }
  return 0;
#endif  // CHARGER_IS_BQ25186
#if IS_ENABLED(CONFIG_POWEROFF)
  sys_poweroff();
#endif  // IS_ENABLED(CONFIG_POWEROFF)
  return -ENOTSUP;
};

int birdsong_reboop() {
  int ret;
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  ret = bootmode_clear();
  if (ret != 0) {
    LOG_INF("failed to clear boot mode, err %d", ret);
  };
#endif                  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
#if CHARGER_IS_BQ25186  // hard reset with charger if known
  k_sleep(K_MSEC(4));
  i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                            BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x60);
  if (ret < 0) {
    return ret;
  }
  return 0;
#endif  // CHARGER_IS_BQ25186
  sys_reboot(SYS_REBOOT_COLD);
  return -ENOTSUP;
};

int birdsong_booploader() {
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  int ret;
  ret = bootmode_set(BOOT_MODE_TYPE_BOOTLOADER);
  if (ret != 0) {
    LOG_ERR("failed to set bootloader retention mode, err %d", ret);
  };
  sys_reboot(SYS_REBOOT_WARM);
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  return -ENOTSUP;
}

void birdsong_update_bas_handler(struct k_work* work) {
  int ret;

  bird_pwr->last_bas_update = k_uptime_get();
#if DT_HAS_CHOSEN(skji_charger)
#endif  // DT_HAS_CHOSEN(skji_charger)
#if CHARGER_IS_BQ25186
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
  bird_pwr->pg = chg_stat->pg;
  uint8_t chg  = (chg_stat->last_int_stat0 & BQ25186_STAT0_CHG_STAT_MASK) >> 5;
  if (chg == BQ25186_STAT0_CHG_STAT_NOT_CHARGING) {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
  } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_CURRENT && bird_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_CURRENT);
    bird_pwr->indicator = CONNECTED_CHARGING;
  } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_VOLTAGE && bird_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_VOLTAGE);
    bird_pwr->indicator = CONNECTED_CHARGING;
  } else if (chg == BQ25186_STAT0_CHG_STAT_DONE && bird_pwr->pg) {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_INACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
    bird_pwr->indicator = CONNECTED_CHARGED;
  } else {
    bt_bas_bls_set_battery_charge_state(
        BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
    bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
  };
#endif  // #CHARGER_IS_BQ25186
  if (bird_pwr->pg) {
    bt_bas_bls_set_wired_external_power_source(
        BT_BAS_BLS_WIRED_POWER_CONNECTED);
  } else {
    bt_bas_bls_set_wired_external_power_source(
        BT_BAS_BLS_WIRED_POWER_NOT_CONNECTED);
  };

#if IS_ENABLED(CONFIG_BIRDSONG_HW_BAT_WIDGET)
  birdbat_update_icon_callback();
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HW_BAT_WIDGET)
};

K_WORK_DEFINE(birdsong_update_bas, birdsong_update_bas_handler);

void birdbat_checkin_handler(struct k_timer* dummy) {
  k_work_submit(&birdsong_update_bas);
};

K_TIMER_DEFINE(birdbat_checkin, birdbat_checkin_handler, NULL);

static void bird_pwr_callback(struct input_event* evt, void* user_data) {
  int ret;
  ARG_UNUSED(user_data);
  switch (evt->code) {
    case INPUT_KEY_SLEEP:
      if (evt->value) {
        ret = birdsong_pwroff();
        if (ret < 0) {
          LOG_ERR("power off failed");
        };
      };
      break;
    case INPUT_KEY_COFFEE:
      if (evt->value) {
        ret = birdsong_booploader();
        if (ret < 0) {
          LOG_ERR("booploader failed");
        };
      };
      break;
    case INPUT_KEY_SYSRQ:
      if (evt->value) {
        k_work_submit(&birdsong_update_bas);
      }
      break;
    default:
      LOG_INF("unsupported input event for birdsong pwrmgmt");
      break;
  };
};

#if CHARGER_IS_BQ25186
INPUT_CALLBACK_DEFINE(chgdev, bird_pwr_callback, NULL);
#else
INPUT_CALLBACK_DEFINE(cqbtns, bird_pwr_callback, NULL);
#endif  // CHARGER_IS_BQ25186

static int birdsong_pwrmgmt_init(void) {
#if DT_HAS_CHOSEN(skji_battery)
  k_msleep(18);
  if (!device_is_ready(skji_battery)) {
    LOG_ERR("battery voltage failed to become ready");
  };
#endif  // DT_HAS_CHOSEN(skji_battery)
  k_timer_start(&birdbat_checkin, K_MSEC(1300), K_SECONDS(18));
  return 0;
};

SYS_INIT(birdsong_pwrmgmt_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);