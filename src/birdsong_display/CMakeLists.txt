# Copyright (c) 2025 eden ariel and ember ana
# https://birdsong.club
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_DISPLAY_BATTERY app PRIVATE widgets/birdbat_widget.c)
target_sources_ifdef(CONFIG_BIRDSONG_DISPLAY_BATTERY app PRIVATE icons/heart_icons.c)
