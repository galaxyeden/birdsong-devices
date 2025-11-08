/*
 * birdsong display home screen
 * Copyright (c) 2025 eden ariel and ember ana
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

LOG_MODULE_DECLARE(skji, CONFIG_APP_LOG_LEVEL);

#include <zephyr/kernel.h>

#if IS_ENABLED(CONFIG_BIRDSONG)
#include <birdsong.h>
#elif IS_ENABLED(CONFIG_BIRDSONG_INDEPENDENT_API)
#include <birdsong/birdsong_independent_api.h>
#else
#define BIRDSONG_DISPLAY_DEMO_ONLY true
#endif  // IS_ENABLED(CONFIG_BIRDSONG)

#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
#include <display/ls0xx_vcom.h>
extern struct ls0xx_birdsong* mem_disp_birds = &ls0xx_birdsong;

void birdsong_display_set_vcom_ms(int ms) {
  mem_disp_birds->vcom_int_app = ms;
  return 0;
};
#endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)

extern struct k_msgq display_msgq;

int birdsong_display_init() {
  
};

SYS_INIT(birdsong_display_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);