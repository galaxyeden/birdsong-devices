# Copyright (c) 2026 eden ariel and ember ana
# https://codeberg.org/birdsong
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_HW_SHELL app PRIVATE birdsong_hw_shell.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_PWRMGMT app PRIVATE birdsong_hw_pwrmgmt.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_PWRMGMT app PRIVATE birdsong_hw_pwrmgmt.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_API app PRIVATE birdsong_hw_api.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_SETTINGS app PRIVATE birdsong_hw_settings.c)

