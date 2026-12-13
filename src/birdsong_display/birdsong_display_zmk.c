/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong display zmk listener
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/birdsong_display_zmk.h>

struct birdsong_status birdsong_status = {
  .current_layer = 0,
  .output_indicator = 0,
};
struct birdsong_status* birds_status = &birdsong_status;

static int birdsong_zmk_listener(const zmk_event_t *zmkevent) {

};

BIRDSONG_LISTENER(birdsong_zmk_listener, birdsong_zmk_update_callback);

BIRDSONG_SUBSCRIPTION(birdsong_zmk_listener, zmk_layer_state_changed);
BIRDSONG_SUBSCRIPTION(birdsong_zmk_listener, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
BIRDSONG_SUBSCRIPTION(birdsong_zmk_listener, birdsong_ble_active_profile_changed);
#endif // # IS_ENABLED(CONFIG_BIRDSONG_BLE)