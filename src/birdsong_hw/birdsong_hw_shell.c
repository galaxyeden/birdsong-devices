/*
 * birdsong hardware dev shell menu
 * Copyright (c) 2025 eden ariel and ember ana
 * exception - Rick Astley lyrics included as artistic quotation
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong_hw_pwrmgmt.h>
#include <coquette/coquette_glow_cmds.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <nrfx_clock.h>

#include <zephyr/bindesc.h>
#include <zephyr/device.h>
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

#include <birdsong_hw_pwrmgmt.h>
#include <coquette/coquette_glow_cmds.h>

#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
extern struct birdsong_pwr_stats* bird_pwr;
#endif // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)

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
#endif  // IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)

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

int birdsong_status_callback(const struct shell* shell, size_t argc,
                             char** argv) {
  printf("\nyou know the rules, and so do i,\n");
  printf("trans rights are human rights!\n\n");
  printf("birdsong device info:\n\n");
  printf("controller:   %s\n", CONFIG_BIRDSONG_NAME);
  printf("board:        %s\n", CONFIG_BOARD_TARGET);
  printf("version:      %s\n", BINDESC_GET_STR(app_build_version));
  printf("built at:     %s\n", BINDESC_GET_STR(build_date_time_string));
#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
  printf("bat mv:       %d\n", (int)bird_pwr->mv);
  printf("bat percent:  %d\n", bird_pwr->bat_percent);
  printf("power good?:  %s\n", bird_pwr->pg ? "yes" : "no");
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
  return 0;
};

#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
static int glow_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  ret = cq_glow_set(strtol(argv[1], NULL, 16));
  if (ret < 0) {
    printf("glow set command failed, err %d", ret);
  };
  return 0;
};
static int glow_fireflies_callback(const struct shell* shell, size_t argc,
                                   char** argv) {
  int ret;
  ret = fireflies_test_sync();
  if (ret < 0) {
    printf("fireflies command failed, err %d", ret);
  };
  return 0;
};
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)

#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
int poweroff_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\neepy time, nini 🥱\n");
  ret = birdsong_pwroff();
  if (ret < 0) {
    printf("ahh, can't eepy, err %d\n", ret);
  };
  return 0;
};

int reboop_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\nrebooping you! 🥺\n");
  ret = birdsong_reboop();
  if (ret < 0) {
    printf("no reboop?, err %d\n", ret);
  };
  return 0;
};

int booploader_callback(const struct shell* shell, size_t argc, char** argv) {
  int ret;
  printf("\nupgrade time??? 🥺🥺🥺\n");
  ret = birdsong_booploader();
  if (ret < 0) {
    printf("no upgrade 😭, err %d\n", ret);
  };
  return 0;
};
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)

SHELL_STATIC_SUBCMD_SET_CREATE(
    birdsDev, SHELL_CMD(info, NULL, "about birdsong", rickroll),
    SHELL_CMD(status, NULL, "device status", birdsong_status_callback),
#if IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)
    SHELL_CMD(snail, NULL, "set hf clock to 64 MHz", hfclk64Callback),
    SHELL_CMD(cheetah, NULL, "set hf clock to 128 MHz", hfclk128Callback),
#endif  // IS_ENABLED(CONFIG_CLOCK_CONTROL_NRF)
#if DT_NODE_EXISTS(DT_NODELABEL(clktest))
    SHELL_CMD_ARG(clktest, NULL, "toggle pin at tick interval, 0 to stop",
                  clktest_callback, 2, 0),
#endif  // DT_NODE_EXISTS(DT_NODELABEL(clktest))
#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
    SHELL_CMD_ARG(glow, NULL, "glow at brightness setting", glow_callback, 2,
                  0),
    SHELL_CMD(glow_fireflies, NULL, "fireflies sync animation",
              glow_fireflies_callback),
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
#if IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
    SHELL_CMD(poweroff, NULL, "power off", poweroff_callback),
    SHELL_CMD(reboop, NULL, "reboop", reboop_callback),
    SHELL_CMD(booploader, NULL, "booploader", booploader_callback),
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HW_PWRMGMT)
    SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(birds, &birdsDev, "birdsong hardware devtools", NULL);
