# Copyright (c) 2025 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

add_subdirectory(coquette)
add_subdirectory(booploader)
add_subdirectory(birdsong_hw)

if(CONFIG_BIRDSONG_HW_ZMK)
add_subdirectory(behaviors)
endif()