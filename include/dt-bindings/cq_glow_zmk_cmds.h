/*
 * Copyright (c) 2025 eden ariel and ember ana
 * coquette fireflies lighting system
 * a work in progress!
 *
 * zmk integration command definitions
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

// devicetree binding commands

#define ON_CMD      0
#define OFF_CMD     1
#define TOG_CMD     2
#define BRI_REL_CMD 3
#define BRI_ABS_CMD 4

#define ON          ON_CMD 0
#define OFF         OFF_CMD 0
#define TOG         TOG_CMD 0
#define BRI_REL     BRI_REL_CMD
#define BRI_ABS     BRI_ABS_CMD