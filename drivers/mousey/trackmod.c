/*
 * zephyr,input module for "trackpoint"-like ps/2 devices
 * intended as keyboard mods
 * Copyright (c) 2025 eden ariel
 * 
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT skji_trackmod






static int skji_trackmod_init(void) {

};

DT_INST_FOREACH_STATUS_OKAY(TRACKMOD_DEFINE)