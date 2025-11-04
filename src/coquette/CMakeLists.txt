# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_LVGL)
target_sources_ifdef(CONFIG_BOARD_COQUETTE app PRIVATE cq_background.c)
endif()