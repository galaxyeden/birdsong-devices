/*
 * Copyright (c) 2026 eden ariel and ember ana
 * fireflies hardware commands
 * zmk integration
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

int brightness_inc(void);
int brightness_dec(void);
int chroma_inc(void);
int chroma_dec(void);
int hue_inc(void);
int hue_dec(void);
int speed_inc(void);
int speed_dec(void);
int fx_next(void);
int fx_prev(void);
int ff_enable(void);
int ff_disable(void);
int ff_toggle(void);
