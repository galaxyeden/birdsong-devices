# Copyright (c) 2026 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

add_subdirectory(coquette)
add_subdirectory(booploader)
add_subdirectory(birdsong_hw)
add_subdirectory(birdsong_display)

if(CONFIG_BIRDSONG_HW_ZMK)
add_subdirectory(behaviors)
endif()
