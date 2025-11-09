/*
 * birdsong - musically focused input device firmware
 * app-independent settings subsystem headers
 *
 * Copyright (c) 2025 eden ariel and the birdsong team
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include <stdint.h>
#include <stddef.h>

struct birdsong_settings_value {
  size_t  len;
  void*   dest;
  uint8_t fetched;
};
