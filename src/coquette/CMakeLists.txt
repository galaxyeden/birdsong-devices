# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

cmake_minimum_required(VERSION 4.1)

target_sources_ifdef(CONFIG_COQUETTE_DEV_SHELL app PRIVATE coquette_dev_shell.c)
target_sources_ifdef(CONFIG_COQUETTE_PWRMGMT app PRIVATE coquette_pwrmgmt.c)
target_sources_ifdef(CONFIG_COQUETTE_BAT_WIDGET app PRIVATE birdbat_widget.c)
target_sources_ifdef(CONFIG_COQUETTE_BAT_WIDGET app PRIVATE heart_icons.c)
target_sources_ifdef(CONFIG_COQUETTE_BAT_WIDGET app PRIVATE cq_background.c)