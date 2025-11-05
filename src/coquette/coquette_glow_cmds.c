/*
 * birdsong hardware glow cmds
 * for UV lights on an lp5814
 *
 * Copyright (c) 2025 eden ariel and ember ana
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <coquette/coquette_glow_cmds.h>
#include <led/lp5814.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>

#if DT_NODE_EXISTS(DT_ALIAS(ffglow))
static const struct device* cqglow = DEVICE_DT_GET(DT_ALIAS(ffglow));
static const struct device* i2cglow =
    DEVICE_DT_GET(DT_PARENT(DT_ALIAS(ffglow)));
#elif DT_HAS_COMPAT_STATUS_OKAY(ti_lp5814);
static const struct device* cqglow =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_lp5814));
static const struct device* i2cglow =
    DEVICE_DT_GET(DT_PARENT(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_lp5814)));
#else
#error "coquette glow commands require a compatible lp5814 driver"
#endif  // DT_NODE_EXISTS(DT_ALIAS(ffglow))

// settings
static uint8_t fireflysyncsetup[12] = {0x00, 0x0F, 0x2F, 0xFF, 0x44, 0x44,
                                       0xEE, 0x00, 0x00, 0x33, 0x00, 0x0F};

// firefly flash patterns
static uint8_t firefliesone[9]   = {0x23, 0x01, 0x18, 0x82, 0xbb,
                                    0x39, 0x18, 0x22, 0x22};
static uint8_t firefliestwo[9]   = {0x65, 0x01, 0x18, 0x82, 0xbb,
                                    0x39, 0x18, 0x22, 0x22};
static uint8_t firefliesthree[9] = {0x32, 0x01, 0x18, 0x82, 0xbb,
                                    0x39, 0x18, 0x22, 0x22};
static uint8_t firefliesfour[9]  = {0x74, 0x01, 0x18, 0x82, 0xbb,
                                    0x39, 0x18, 0x22, 0x22};

int cq_glow_enable() {
  int ret;
  ret = pm_device_action_run(cqglow, PM_DEVICE_ACTION_RESUME);
  if ((ret != -EALREADY) && (ret < 0)) {
    printf("pm resume failed, err: %d\n", ret);
    return ret;
  }
  printf("🧚🧚🧚good morning cuties!!!🧚🧚🧚\n");
  return 0;
};

int cq_glow_disable() {
  int ret;
  ret = pm_device_action_run(cqglow, PM_DEVICE_ACTION_SUSPEND);
  if ((ret != -EALREADY) && (ret < 0)) {
    printf("pm suspend failed, err: %d\n", ret);
    return ret;
  }
  printf("no fireflies? 🥺\n");
  return 0;
};

int cq_glow_set(int glow) {
  i2c_configure(i2cglow, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  // disable if 0x00
  if (glow == 0x00) {
    int ret;
    ret = cq_glow_disable();
    if (ret < 0) {
      printf("eepy hard!!!\n");
      return ret;
    }
    return 0;
  };
  // enable otherwise
  int ret;
  ret = cq_glow_enable();
  if (ret < 0) {
    printf("waking hard!!!\n");
    return ret;
  };

  ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_DEV_CONFIG3, 0xF0);
  if (ret < 0) {
    printf("set pwm manual failed\n");
    return ret;
  };
  ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_UPDATE_CMD, 0x55);
  if (ret < 0) {
    printf("settings update failed\n");
    return ret;
  };

  // set brightness
  int i;
  for (i = 0; i < 4; i++) {
    ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR,
                             LP5814_OUT0_MANUAL_PWM + i, glow);
  };
  if (ret < 0) {
    printf("pwm brightness update failed for channel %d\n", i);
    return ret;
  };

  printf("💖 here we glow again! 💖\n");
  return 0;
};

int fireflies_test_sync() {
  i2c_configure(i2cglow, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  // enable fireflies
  int ret;
  ret = cq_glow_enable();
  if (ret < 0) {
    printf("waking hard!!!\n");
    return ret;
  };
  ret = i2c_burst_write(i2cglow, LP5814_I2C_ADDR, LP5814_DEV_CONFIG0,
                        fireflysyncsetup, sizeof(fireflysyncsetup));
  if (ret < 0) {
    printf("settings write failed\n");
    return ret;
  };
  ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_UPDATE_CMD, 0x55);
  if (ret < 0) {
    printf("settings update failed\n");
    return ret;
  };
  ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_STOP_CMD, 0xAA);
  if (ret < 0) {
    printf("stop engine failed\n");
    return ret;
  };
  ret = i2c_burst_write(i2cglow, LP5814_I2C_ADDR, LP5814_PATTERN0_PAUSE_TIME,
                        firefliesone, sizeof(firefliesone));
  if (ret < 0) {
    printf("pattern 0 write failed\n");
    return ret;
  };
  ret = i2c_burst_write(i2cglow, LP5814_I2C_ADDR, LP5814_PATTERN1_PAUSE_TIME,
                        firefliestwo, sizeof(firefliestwo));
  if (ret < 0) {
    printf("pattern 1 write failed\n");
    return ret;
  };
  ret = i2c_burst_write(i2cglow, LP5814_I2C_ADDR, LP5814_PATTERN2_PAUSE_TIME,
                        firefliesthree, sizeof(firefliesthree));
  if (ret < 0) {
    printf("pattern 2 write failed\n");
    return ret;
  };
  ret = i2c_burst_write(i2cglow, LP5814_I2C_ADDR, LP5814_PATTERN3_PAUSE_TIME,
                        firefliesfour, sizeof(firefliesfour));
  if (ret < 0) {
    printf("pattern 3 write failed\n");
    return ret;
  };
  ret = i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_START_CMD, 0xFF);
  if (ret < 0) {
    printf("starting the fireflies failed 🫥\n");
    return ret;
  };
  printf("💖 the fireflies flash together 💖\n");
  return 0;
};
