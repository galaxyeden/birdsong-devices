/*
 * birdsong-independent api
 * creates the required api to use birdsong hardware without birdsong
 * 
 * Copyright (c) 2025 eden ariel and ember ana
 * 
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/kernel.h>

#include <birdsong/birdsong_independent_api.h>

K_MSGQ_DEFINE(display_msgq, sizeof(struct birdsong_display_message), 10, 1);

int birdsong_send_display_update(enum birdsong_display_ctrl_cmd command) {
  int ret;
  struct birdsong_display_message dispmsg = {
    .command = (uint8_t)command,
  };
  ret = k_msgq_put(&display_msgq, &dispmsg, K_NO_WAIT);
  if(ret < 0) {
    return ret;
  };
  return 0;
};