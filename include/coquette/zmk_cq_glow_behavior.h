/*
 * Copyright (c) 2025 eden ariel and ember ana
 * coquette glow led test
 * zmk integration
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#define CQ_GLOW_DEF_BRI 0x36

struct cq_glow_state {
  bool    en;
  uint8_t bri;
};

struct direct_immediate_value {
	size_t len;
	void *dest;
	uint8_t fetched;
};

int direct_loader_immediate_value(const char* name, size_t len,
                                         settings_read_cb read_cb, void* cb_arg,
                                         void* param);
int load_immediate_value(const char* name, void* dest, size_t len);
int cq_glow_save(void);
int cq_glow_read(void);
static int cq_glow_init(void);
int cq_glow_set_bri(uint8_t bri);
int cq_glow_on(void);
int cq_glow_off(void);
int cq_glow_enable_tog(void);
int cq_glow_rel_bri(int delta);
int cq_glow_abs_bri(int abs);
