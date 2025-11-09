# Copyright (c) 2025 eden ariel and ember ana
# https://codeberg.org/birdsong
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_HW_SHELL app PRIVATE birdsong_hw_shell.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_PWRMGMT app PRIVATE birdsong_hw_pwrmgmt.c)
target_sources_ifdef(CONFIG_BIRDSONG_HW_PWRMGMT app PRIVATE birdsong_hw_pwrmgmt.c)
target_sources_ifdef(CONFIG_BIRDSONG_INDEPENDENT_API app PRIVATE birdsong_independent_api.c)
target_sources_ifdef(CONFIG_BIRDSONG_INDEPENDENT_SETTINGS app PRIVATE birdsong_independent_settings.c)

