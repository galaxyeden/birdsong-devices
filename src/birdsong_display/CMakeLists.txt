# Copyright (c) 2025 eden ariel and ember ana
# https://codeberg.org/birdsong
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_BAT_WIDGET app PRIVATE birdbat_widget.c)
target_sources_ifdef(CONFIG_BIRDSONG_BAT_WIDGET app PRIVATE widgets/heart_icons.c)