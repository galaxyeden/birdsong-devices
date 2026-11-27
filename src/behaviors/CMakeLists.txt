# Copyright (c) 2026 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_ZMK)
if(CONFIG_LED_LP5814 OR CONFIG_LP50XX)
  target_sources(app PRIVATE zmk_cq_glow_behavior.c)
endif()
target_sources_ifdef(CONFIG_BOARD_COQUETTE_NRF5340_CPUAPP app PRIVATE zmk_cq_hw_cmds_behavior.c)
target_sources_ifdef(CONFIG_BOARD_FAYGELE app PRIVATE zmk_faygele_hw_cmds_behavior.c)
endif()
