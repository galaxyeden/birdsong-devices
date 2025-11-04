/*
 * birdsong hardware dev shell menu
 * Copyright (c) 2025 eden ariel and ember ana
 * exception - Rick Astley lyrics included as artistic quotation
 * SPDX-License-Identifier: EUPL-1.2
 */
#include <birdsong_hw_dev_shell.h>
#include <birdsong_hw_pwrmgmt.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <nrfx_clock.h>

#include <zephyr/bindesc.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>

// yes we need a rickroll
static int rickroll(const struct shell* shell, size_t argc, char** argv) {
  printf(
      "We\'re no strangers to love\n"
      "You know the rules and so do I\n"
      "A full commitment\'s what I\'m thinkin\' of\n"
      "\nYou wouldn\'t get this from anyother guy\n"
      "I just wanna tell you how I\'m feeling\n"
      "\nGotta make you understand\n"
      "Never gonna give you up,\n"
      "  never gonna let you down\n"
      "Never gonna run around and desert you\n"
      "Never gonna make you cry,\n"
      "  never gonna say goodbye\n"
      "Never gonna tell a lie and hurt you\n");
  return 0;
};

#if IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)
static int hfclk64Callback(const struct shell* shell, size_t argc,
                           char** argv) {
  nrfx_clock_divider_set(NRF_CLOCK_DOMAIN_HFCLK, NRF_CLOCK_HFCLK_DIV_2);
  printf("slow down and smell the roses, there's no hurry\n");
  return 0;
};

static int hfclk128Callback(const struct shell* shell, size_t argc,
                            char** argv) {
  nrfx_clock_divider_set(NRF_CLOCK_DOMAIN_HFCLK, NRF_CLOCK_HFCLK_DIV_1);
  printf("here we go... hang on tight!\n");
  return 0;
};
#endif // IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)

#if DT_NODE_EXISTS(DT_NODELABEL(clktest))

static const struct gpio_dt_spec clktest_gpio =
    GPIO_DT_SPEC_GET(DT_NODELABEL(clktest), gpios);

void clock_test_handler(struct k_timer* dummy) {
  gpio_pin_toggle_dt(&clktest_gpio);
};

K_TIMER_DEFINE(blinkclk, clock_test_handler, NULL);

int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  int ticks = strtol(argv[1], NULL, 10);
  int ret;
  if (!gpio_is_ready_dt(&clktest_gpio)) {
    return -ENODEV;
  };
  ret = gpio_pin_configure_dt(&clktest_gpio, GPIO_OUTPUT_ACTIVE);
  if (ret < 0) {
    return ret;
  };
  if (ticks <= 0) {
    k_timer_stop(&blinkclk);
  } else {
    k_timer_start(&blinkclk, K_TICKS(ticks), K_TICKS(ticks));
  };
  return 0;
};

#endif  // DT_NODE_EXISTS(DT_NODELABEL(clktest))

int birdsong_status_callback(const struct shell* shell, size_t argc, char** argv) {
  printf("\nyou know the rules, and so do i,\n");
  printf("trans rights are human rights!\n\n");
  printf("birdsong device info:\n\n");
  printf("controller:   %s\n", CONFIG_BIRDSONG_NAME)
  printf("board:        %s\n", CONFIG_BOARD_TARGET);
  printf("version:      %s\n", BINDESC_GET_STR(app_build_version));
  printf("built at:     %s\n", BINDESC_GET_STR(build_date_time_string));
#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
  printf("bat mv:       %d\n", birdsong_get_battery_mv());
  printf("bat percent:  %d\n", birdsong_get_battery_percent());
#endif // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
  return 0;
};

#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
int poweroff_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\neepy time, nini 🥱\n");
  ret = birdsong_pwroff();
  if(ret < 0) {
    printf("ahh, can't eepy, err %d\n", ret);
  };
  return 0;
};

int reboop_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\nrebooping you! 🥺\n");
  ret = birdsong_reboop();
  if(ret < 0) {
    printf("no reboop?, err %d\n", ret);
  };
  return 0;
};

int booploader_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\nupgrade time??? 🥺🥺🥺\n");
  ret = birdsong_booploader();
  if(ret < 0) {
    printf("no upgrade 😭, err %d\n", ret);
  };
  return 0;
};
#endif // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)

#if DT_NODE_EXISTS(DT_ALIAS(ffglow))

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

static const struct device* cqglow = DEVICE_DT_GET(DT_ALIAS(ffglow));
static const struct device* i2cglow =
    DEVICE_DT_GET(DT_PARENT(DT_ALIAS(ffglow)));
static int glowEnable() {
  int ret;
  ret = pm_device_action_run(cqglow, PM_DEVICE_ACTION_RESUME);
  if ((ret != -EALREADY) && (ret < 0)) {
    printf("pm resume failed, err: %d\n", ret);
    return ret;
  }
  printf("🧚🧚🧚good morning cuties!!!🧚🧚🧚\n");
  return 0;
};

static int glowEepy() {
  int ret;
  ret = pm_device_action_run(cqglow, PM_DEVICE_ACTION_SUSPEND);
  if ((ret != -EALREADY) && (ret < 0)) {
    printf("pm suspend failed, err: %d\n", ret);
    return ret;
  }
  printf("no fireflies? 🥺\n");
  return 0;
};

static int glowStatus(const struct shell* shell, size_t argc, char** argv) {
  printf("no status command yet, not even a rickroll, sorry\n");
  return 0;
};

static int glowCallback(const struct shell* shell, size_t argc, char** argv) {
  i2c_configure(i2cglow, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  // disable if 0x00
  if (strtol(argv[1], NULL, 16) == 0x00) {
    int ret;
    ret = glowEepy();
    if (ret < 0) {
      printf("eepy hard!!!\n");
      return ret;
    }
    return 0;
  };
  // enable otherwise
  int ret;
  ret = glowEnable();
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
    ret =
        i2c_reg_write_byte(i2cglow, LP5814_I2C_ADDR, LP5814_OUT0_MANUAL_PWM + i,
                           strtol(argv[1], NULL, 16));
  };
  if (ret < 0) {
    printf("pwm brightness update failed for channel %d\n", i);
    return ret;
  };

  printf("💖 here we glow again! 💖\n");
  return 0;
}

static int firefliesSync() {
  i2c_configure(i2cglow, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  // enable fireflies
  int ret;
  ret = glowEnable();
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
}

#endif

SHELL_STATIC_SUBCMD_SET_CREATE(
    cqDev, SHELL_CMD(info, NULL, "about birdsong", rickroll),
    SHELL_CMD(status, NULL, "device status", birdsong_status_callback),
#if IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)
    SHELL_CMD(snail, NULL, "set hf clock to 64 MHz", hfclk64Callback),
    SHELL_CMD(cheetah, NULL, "set hf clock to 128 MHz", hfclk128Callback),
#endif // IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)
#if DT_NODE_EXISTS(DT_NODELABEL(clktest))
    SHELL_CMD_ARG(clktest, NULL, "toggle pin at tick interval, 0 to stop",
                  clktest_callback, 2, 0),
#endif  // DT_NODE_EXISTS(DT_NODELABEL(clktest))
#if DT_NODE_EXISTS(DT_ALIAS(ffglow))
    SHELL_CMD_ARG(glow, NULL, "glow at brightness setting", glowCallback, 2, 0),
    SHELL_CMD(glow_stat, NULL, "glow status", glowStatus),
    SHELL_CMD(glow_fireflies, NULL, "fireflies – animation test pattern",
              firefliesSync),
#endif  // DT_NODE_EXISTS(DT_ALIAS(ffglow))
#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
    SHELL_CMD(poweroff, NULL, "power off", poweroff_callback),
    SHELL_CMD(reboop, NULL, "reboop",
              reboop_callback),
    SHELL_CMD(booploader, NULL, "booploader",
              booploader_callback),
#endif // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
    SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(birds, &cqDev, "birdsong devtools", NULL);
