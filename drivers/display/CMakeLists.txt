# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

zephyr_library_amend()
zephyr_library_sources_ifdef(CONFIG_DISPLAY_LS0XX_BIRDSONG ls0xx_birdsong.c)
