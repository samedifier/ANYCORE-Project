/*
 * ANYCORE
 * Copyright (C) 2026 Samed
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License, version 2 only,
 * as published by the Free Software Foundation.
 * With the ANYCORE/VANILLA linking exception: programs that link or load this library
 * may keep their own license (see the LICENSE file).
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the LICENSE file for the full license text.
 */

#ifndef ANYCORE_TIME_MANAGER_H
#define ANYCORE_TIME_MANAGER_H

#include <stdint.h>
#include "configuration.h"

typedef struct {
    uint64_t frameStart; // ANYCORE_nowNs() at the start of the frame

    uint64_t frame;

    double deltaTime;
    double elapsed;
} ANYCORE_TimeManager;
    
#endif // ANYCORE_TIME_MANAGER_H