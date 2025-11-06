# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_HW_SHELL app PRIVATE birdsong_hw_shell.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_PWRMGMT app PRIVATE birdsong_hw_pwrmgmt.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_BAT_WIDGET app PRIVATE birdbat_widget.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_BAT_WIDGET app PRIVATE heart_icons.c)
target_sources_ifdef(CONFIG_BIRDSONG_SHELL_BLE_PASSTHROUGH app PRIVATE ble_passthrough.c)