# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

zephyr_library_amend()
zephyr_library_sources_ifdef(CONFIG_LED_LP5814 lp5814.c)
zephyr_library_sources_ifdef(CONFIG_LED_LP5868 lp5868.c)
