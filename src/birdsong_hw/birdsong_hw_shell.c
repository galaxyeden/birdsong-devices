/*
 * birdsong hardware dev shell menu
 * Copyright (c) 2025 eden ariel and ember ana
 * exception - Rick Astley lyrics included as artistic quotation
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/hw_shell.h>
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
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>

#include <birdsong_hw_pwrmgmt.h>
#include <coquette/coquette_glow_cmds.h>
#include <display/ls0xx_vcom.h>

LOG_MODULE_DECLARE(skji, CONFIG_APP_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
extern struct birdsong_pwr_stats* bird_pwr;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)

// switch to Zephyr shell
static int zephyr_shell_callback(const struct shell* shell, size_t argc,
                                 char** argv) {
  printf("%stime to look at the Zephyr shell together?%s\n", TERM_COLOR(69),
         TERM_CLR_STYLE);
  shell_set_root_cmd(NULL);
  return 0;
};

// yes we need a rickroll
static int rickroll(const struct shell* shell, size_t argc, char** argv) {
  printf(
      "\n%sWe\'re no strangers to love\n\n"
      "%sYou know the rules and so do I\n"
      "A full commitment\'s what I\'m thinkin\' of\n"
      "\n%sYou wouldn\'t get this from any other guy\n\n"
      "%sI just wanna tell you how I\'m feeling\n"
      "\n%sGotta make you understand\n\n"
      "%sNever gonna give you up,\n"
      "  never gonna let you down\n"
      "Never gonna run around and desert you\n"
      "Never gonna make you cry,\n"
      "  never gonna say goodbye\n"
      "Never gonna tell a lie and hurt you%s\n\n",
      TERM_COLOR(81), TERM_COLOR(219), TERM_COLOR(81), TERM_COLOR(219),
      TERM_COLOR(81), TERM_COLOR(219), TERM_CLR_STYLE);
  return 0;
};

#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
extern struct ls0xx_birdsong* mem_disp_birds;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
static int vcom_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  int vcom                        = strtol(argv[1], NULL, 10);
  mem_disp_birds->vcom_int_app = vcom > 1000 ? 1000 : vcom <= 0 ? 1 : vcom;
  printf("%sls0xx vcom inversion every %dms set!%s\n", TERM_COLOR(49),
         mem_disp_birds->vcom_int_app, TERM_CLR_STYLE);
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
  printf("%sbirdsong doesn't control your display!%s\n", TERM_COLOR(196),
         TERM_CLR_STYLE);
  return -ENOTSUP;
};

static int clock_speed_callback(const struct shell* shell, size_t argc,
                                char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_SHELL_CLOCK)
  int spd = strtol(argv[1], NULL, 10);
  if (spd == 128) {
    nrfx_clock_divider_set(NRF_CLOCK_DOMAIN_HFCLK, NRF_CLOCK_HFCLK_DIV_1);
    printf("%shere we go... hang on tight... now 128 MHz!\n%s", TERM_COLOR(165),
           TERM_CLR_STYLE);
    return 0;
  } else if (spd == 64) {
    nrfx_clock_divider_set(NRF_CLOCK_DOMAIN_HFCLK, NRF_CLOCK_HFCLK_DIV_2);
    printf("%sslow down and smell the roses, there's no hurry at 64 MHz %s\n",
           TERM_COLOR(197), TERM_CLR_STYLE);
    return 0;
  } else {
    printf("%snRF5340 CPUAPP core can run only at 64 or 128 MHz, sorry!\n%s",
           TERM_COLOR(196), TERM_CLR_STYLE);
    return -EINVAL;
  };
#endif  // IS_ENABLED(CONFIG_BIRDSONG_SHELL_CLOCK)
  printf("%sbirdsong doesn't control time!\n%s", TERM_COLOR(196),
         TERM_CLR_STYLE);
  return -ENOTSUP;
};

#if DT_NODE_EXISTS(DT_NODELABEL(clktest))

static const struct gpio_dt_spec clktest_gpio =
    GPIO_DT_SPEC_GET(DT_NODELABEL(clktest), gpios);

void clock_test_handler(struct k_timer* dummy) {
  gpio_pin_toggle_dt(&clktest_gpio);
};

K_TIMER_DEFINE(blinkclk, clock_test_handler, NULL);

int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  int ticks = strtol(argv[1], NULL, 10);
  printf("\n%stoggling clktest pin every %d ticks%s\n", TERM_COLOR(27), ticks,
         TERM_CLR_STYLE);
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
#else
int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  int ticks = strtol(argv[1], NULL, 10);
  printf("\n%sno node labeled clktest, test impossible%s\n", TERM_COLOR(196),
         TERM_CLR_STYLE);
  return 0;
};
#endif  // DT_NODE_EXISTS(DT_NODELABEL(clktest))

int birdsong_status_callback(const struct shell* shell, size_t argc,
                             char** argv) {
  printf("\n%syou know the rules, and so do i,%s\n", TERM_COLOR(45),
         TERM_CLR_STYLE);
  printf("%strans rights %sare %shuman rights!%s\n\n", TERM_COLOR(219),
         TERM_COLOR(255), TERM_COLOR(81), TERM_CLR_STYLE);
  printf("%s%sbirdsong device info:%s\n\n", TERM_BOLD, TERM_COLOR(201),
         TERM_CLR_STYLE);
  k_usleep(86);
  printf("%sname:         %s%s%s\n", TERM_COLOR(165), TERM_COLOR(212),
         CONFIG_BIRDSONG_NAME, TERM_CLR_STYLE);
  printf("%sboard:        %s%s%s\n", TERM_COLOR(165), TERM_COLOR(122),
         CONFIG_BOARD_TARGET, TERM_CLR_STYLE);
  printf("%sapp:          %s%s%s\n", TERM_COLOR(165), TERM_COLOR(9),
         CONFIG_RUNNING_APP_NAME, TERM_CLR_STYLE);
  printf("%sversion:      %s%s%s\n", TERM_COLOR(165), TERM_COLOR(105),
         BINDESC_GET_STR(app_build_version), TERM_CLR_STYLE);
  printf("%sbuilt at:     %s%s%s\n", TERM_COLOR(165), TERM_COLOR(81),
         BINDESC_GET_STR(build_date_time_string), TERM_CLR_STYLE);
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("%sbat voltage:  %s%d%s%s\n", TERM_COLOR(165), TERM_COLOR(225),
         bird_pwr->mv, " mV", TERM_CLR_STYLE);
  printf("%sbat level:    %s%d%s%s\n", TERM_COLOR(165), TERM_COLOR(208),
         bird_pwr->bat_percent, "%", TERM_CLR_STYLE);
  k_usleep(86);
  printf("%spower good?:  %s%s%s\n", TERM_COLOR(165), TERM_COLOR(198),
         bird_pwr->pg ? "yes" : "no", TERM_CLR_STYLE);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  k_usleep(86);
  printf("%suptime:       %s%lld%s\n", TERM_COLOR(165), TERM_COLOR(46),
         k_uptime_get(), TERM_CLR_STYLE);
  return 0;
};

// command list
static int print_birdsong_cmd_list(void) {
  k_msleep(18);
  printf("\n");
  printf("%s       🬭🬭 🬖🬋🬢 🬭🬭               %s🬖🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬢%s\n",
         TERM_COLOR(45), TERM_COLOR(198), TERM_CLR_STYLE);
  printf("%s      🬔  🬧🬀 🬁🬔  🬧              %s▌ %sbirdsong device%s ▐%s\n",
         TERM_COLOR(45), TERM_COLOR(198), TERM_COLOR(49), TERM_COLOR(198),
         TERM_CLR_STYLE);
  printf("%s      ▌  ▐   ▌  ▐              %s▌ %scontrol menu%s    ▐%s\n",
         TERM_COLOR(45), TERM_COLOR(198), TERM_COLOR(49), TERM_COLOR(198),
         TERM_CLR_STYLE);
  printf("%s      ▌  ▐   ▌  ▐              %s🬈🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬅%s\n",
         TERM_COLOR(45), TERM_COLOR(198), TERM_CLR_STYLE);
  printf("%s      ▌  ▐   ▌  ▐          %scommand list:%s\n", TERM_COLOR(45),
         TERM_COLOR(51), TERM_CLR_STYLE);
  printf("%s🬞🬅🬂🬂🬢 ▌  ▐   ▌  ▐ 🬖🬂🬂🬈🬏    %s- about          - glow%s\n",
         TERM_COLOR(45), TERM_COLOR(196), TERM_CLR_STYLE);
  printf("%s🬁🬢   ▚🬈🬢🬖🬅🬢🬭🬖🬈🬢🬖🬅▞   🬖🬀    %s- status         - fireflies%s\n",
         TERM_COLOR(45), TERM_COLOR(208), TERM_CLR_STYLE);
  printf("%s  🬂🬢               🬖🬂      %s- booploader     - vcom%s\n",
         TERM_COLOR(45), TERM_COLOR(226), TERM_CLR_STYLE);
  printf("%s   ▐      %s🬭🬭🬭%s      ▌       %s- reboop         - clkspd%s\n",
         TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45), TERM_COLOR(118),
         TERM_CLR_STYLE);
  printf("%s   ▐   %s🬭🬋🬂   🬂🬋🬭%s   ▌       %s- pwroff         - clktest%s\n",
         TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45), TERM_COLOR(33),
         TERM_CLR_STYLE);
  printf("%s   ▐ %s🬞🬅   %s🬵▇🬱%s   🬈🬏%s ▌       %s- zephyr         - home%s\n",
         TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(37), TERM_COLOR(255),
         TERM_COLOR(45), TERM_COLOR(93), TERM_CLR_STYLE);
  printf("%s   ▐  %s🬈🬭  %s🬁🬎🬀%s  🬭🬅%s  ▌%s\n", TERM_COLOR(45), TERM_COLOR(255),
         TERM_COLOR(37), TERM_COLOR(255), TERM_COLOR(45), TERM_CLR_STYLE);
  printf("%s    🬈🬏  %s🬂🬋🬭🬭🬭🬋🬂 %s 🬞🬅        %srunning app: %s%s%s\n",
         TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45), TERM_COLOR(129),
         TERM_COLOR(9), CONFIG_RUNNING_APP_NAME, TERM_CLR_STYLE);
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("%s     🬁🬈🬋🬭🬭🬭🬭🬭🬭🬭🬋🬅🬀    %sbattery lvl: %d%s  %spower good?: %s%s\n\n",
         TERM_COLOR(45), TERM_COLOR(84), bird_pwr->mv, "mV", TERM_COLOR(209),
         bird_pwr->pg ? "yes" : "no", TERM_CLR_STYLE);
#else
  printf("%s      🬂🬋🬭🬭🬭🬭🬭🬭🬭🬋🬂 %s\n\n", TERM_COLOR(45), TERM_CLR_STYLE);
#endif  //  IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("  %s©2025 eden ariel, ember ana, and rest of the birdsong team%s\n\n",
         TERM_COLOR(213), TERM_CLR_STYLE);
  printf("                🥺 %s%scodeberg.org/birdsong%s 🥺\n\n", TERM_ITALICS,
         TERM_COLOR(50), TERM_CLR_STYLE);
  printf("          %s~~~~trans rights %sare %shuman rights!!!~~~~%s\n",
         TERM_COLOR(81), TERM_COLOR(255), TERM_COLOR(213), TERM_CLR_STYLE);
  return 0;
};

// init function to switch to birdsong commands
static int birdsong_hw_shell_init(void) {
#if !IS_ENABLED(CONFIG_BIRDSONG)
  printf("\n              %s~~~🦚 welcome to birdsong 🦚~~~%s\n",
         TERM_COLOR(213), TERM_CLR_STYLE);
  printf("       %shardware control shell, run `help` for commands%s\n",
         TERM_COLOR(171), TERM_CLR_STYLE);
  printf("  %s©2025 eden ariel, ember ana, and rest of the birdsong team%s\n",
         TERM_COLOR(85), TERM_CLR_STYLE);
  printf("         %s~~~~trans rights %sare %shuman rights!!!~~~~%s\n",
         TERM_COLOR(81), TERM_COLOR(255), TERM_COLOR(213), TERM_CLR_STYLE);
  shell_set_root_cmd("birdsong");
#endif  // !IS_ENABLED(CONFIG_BIRDSONG)
  return 0;
};

static int birdsong_devtools_shell_set(const struct shell* shell, size_t argc,
                                       char** argv) {
  int ret;
  ret = print_birdsong_cmd_list();
#if IS_ENABLED(CONFIG_BIRDSONG)
  shell_set_root_cmd("birdsong_device");
#else
  shell_set_root_cmd("birdsong");
#endif  // IS_ENABLED(CONFIG_BIRDSONG)
  return ret;
};

static int birdsong_app_shell_callback(const struct shell* shell, size_t argc,
                                       char** argv) {
  int ret;
  ret = print_birdsong_cmd_list();
#if IS_ENABLED(CONFIG_BIRDSONG)
  printf("%stime to play together?%s\n", TERM_COLOR(207), TERM_CLR_STYLE);
  shell_set_root_cmd("birdsong");
#else
  printf("%stime to look at the Zephyr shell together?%s\n", TERM_COLOR(69),
         TERM_CLR_STYLE);
  shell_set_root_cmd(NULL);
#endif  // IS_ENABLED(CONFIG_BIRDSONG)
  return ret;
};

static int glow_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  int ret;
  ret = cq_glow_set(strtol(argv[1], NULL, 16));
  if (ret < 0) {
    printf("glow set command failed, err %d", ret);
  };
#else
  printf("\nwhere are the fireflies?\n");
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  return 0;
};
static int glow_fireflies_callback(const struct shell* shell, size_t argc,
                                   char** argv) {
#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  int ret;
  // note menu doesn't work, only for testing
  printf(
      "%s 𜹶    %s🬦🬂🬢 🬖🬂🬓   %s𜹴   𜹶 %sfireflies ~ "
      "glowy "
      "rgb "
      "for "
      "birdsong! %s𜹩%s\n",
      TERM_COLOR(118), TERM_COLOR(93), TERM_COLOR(118), TERM_COLOR(207),
      TERM_COLOR(118), TERM_CLR_STYLE);
  printf("%s       🬀🬉🬦🬀🬁%s\n", TERM_COLOR(93), TERM_CLR_STYLE);
  printf("%s  🬦🬂🬋🬏  %s🬞🬋🬏%s  🬞🬋🬂🬓        %scontrol menu:%s\n", TERM_COLOR(165),
         TERM_COLOR(48), TERM_COLOR(165), TERM_COLOR(51), TERM_CLR_STYLE);
  printf("%s  ▌  🬁🬢 %s▌𜹓▐%s 🬖🬀  ▐%s\n", TERM_COLOR(165),
         TERM_COLOR(48), TERM_COLOR(165), TERM_CLR_STYLE);
  printf(
      "%s  🬉🬏   🬈%s🬉🬭🬄%s🬅   🬞🬄        %sdance      %s~ light up the night "
      "sky!%s\n",
      TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165), TERM_COLOR(207),
      TERM_COLOR(221), TERM_CLR_STYLE);
  printf(
      "%s   🬈🬭   %s🬘 🬣%s   🬭🬅 %s𜹙       %snext       %s~ "
      "next "
      "dance%s\n",
      TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165), TERM_COLOR(118),
      TERM_COLOR(207), TERM_COLOR(221), TERM_CLR_STYLE);
  printf(
      "%s 𜹩%s   🬂🬢🬏%s▌ ▐%s🬞🬖🬂           %sback       "
      "%s~ "
      "previous "
      "dance%s\n",
      TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
      TERM_COLOR(207), TERM_COLOR(221), TERM_CLR_STYLE);
  printf(
      "%s    🬖🬅🬀🬁%s🬣 🬘%s🬀🬁🬈🬢     %s𜹩    %sbri [val] "
      " "
      "%s~ "
      "set "
      "brightness%s\n",
      TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165), TERM_COLOR(118),
      TERM_COLOR(207), TERM_COLOR(221), TERM_CLR_STYLE);
  printf(
      "%s𜹶  %s🬔    %s🬁🬹🬀%s    🬧         %sdosado     %s~ "
      "swap "
      "control "
      "to/from app%s\n",
      TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
      TERM_COLOR(207), TERM_COLOR(221), TERM_CLR_STYLE);
  printf("%s  🬉🬏  🬭🬅 %s🬞%s 🬈🬭  🬞🬄        %sstats      %s~ fireflies status%s\n",
         TERM_COLOR(165), TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(207),
         TERM_COLOR(221), TERM_CLR_STYLE);
  printf("%s   🬁🬂🬂    %s🬇 🬞%s🬂🬂🬀%s𜹠 𜹔%s\n\n",
         TERM_COLOR(165), TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(118),
         TERM_CLR_STYLE);
  printf(
      "%scodeberg.org/birdsong %s~~~ trans rights %sare %shuman rights! "
      "~~~%s\n",
      TERM_COLOR(49), TERM_COLOR(81), TERM_COLOR(255), TERM_COLOR(213),
      TERM_CLR_STYLE);
  ret = fireflies_test_sync();
  if (ret < 0) {
    printf("fireflies command failed, err %d", ret);
  };
#else
  printf("\nwhere are the fireflies?\n");
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  return 0;
};

int poweroff_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  int ret;
  printf("\neepy time, nini 🥱\n");
  k_msleep(36);
  ret = birdsong_pwroff();
  if (ret < 0) {
    printf("ahh, can't eepy, err %d\n", ret);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("\nimpossible! birdsong pwrmgmt disabled\n");
  return 0;
};

int reboop_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  int ret;
  printf("\n%srebooping you!%s 🥺\n", TERM_COLOR(141), TERM_CLR_STYLE);
  k_msleep(36);
  ret = birdsong_reboop();
  if (ret < 0) {
    printf("%sno reboop?, err %d%s\n", TERM_COLOR(196), ret, TERM_CLR_STYLE);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("\nimpossible! birdsong pwrmgmt disabled\n");
  return 0;
};

int booploader_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  int ret;
  printf("%s\nupgrade time??? 🥺🥺🥺%s\n", TERM_COLOR(203), TERM_CLR_STYLE);
  k_msleep(36);
  ret = birdsong_booploader();
  if (ret < 0) {
    printf("no upgrade 😭, err %d\n", ret);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  printf("\nretention boot mode isn't enabled\n");
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  printf("\n%simpossible! birdsong pwrmgmt disabled%s\n", TERM_COLOR(196),
         TERM_CLR_STYLE);
  return 0;
};

SHELL_STATIC_SUBCMD_SET_CREATE(
    birdsDev, SHELL_CMD(about, NULL, "about birdsong", rickroll),
    SHELL_CMD(status, NULL, "device status", birdsong_status_callback),
    SHELL_CMD_ARG(vcom, NULL, "set vcom interval", vcom_callback, 2, 0),
    SHELL_CMD_ARG(clkspd, NULL, "set hfclk speed", clock_speed_callback, 2, 0),
    SHELL_CMD_ARG(clktest, NULL, "toggle pin at tick interval, 0 to stop",
                  clktest_callback, 2, 0),
    SHELL_CMD_ARG(glow, NULL, "glow at brightness setting", glow_callback, 2,
                  0),
    SHELL_CMD(fireflies, NULL, "fireflies sync animation",
              glow_fireflies_callback),
    SHELL_CMD(pwroff, NULL, "power off", poweroff_callback),
    SHELL_CMD(reboop, NULL, "reboop", reboop_callback),
    SHELL_CMD(booploader, NULL, "booploader", booploader_callback),
    SHELL_CMD(zephyr, NULL, "return to Zephyr shell", zephyr_shell_callback),
    SHELL_CMD(home, NULL, "return to Zephyr shell",
              birdsong_app_shell_callback),
    SHELL_SUBCMD_SET_END);
#if IS_ENABLED(CONFIG_BIRDSONG)
SHELL_CMD_REGISTER(birdsong_device, &birdsDev, "birdsong hardware devtools",
                   birdsong_devtools_shell_set);
#else
SHELL_CMD_REGISTER(birdsong, &birdsDev, "birdsong hardware devtools",
                   birdsong_devtools_shell_set);
#endif  // IS_ENABLED(CONFIG_BIRDSONG)

SYS_INIT(birdsong_hw_shell_init, APPLICATION, CONFIG_BIRDSONG_SHELL_INIT_PRI);