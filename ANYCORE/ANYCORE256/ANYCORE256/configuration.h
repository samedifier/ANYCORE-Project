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

#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include "primitives.h"

#define OFF 0
#define ON  1

#define SPACE_2D         2
#define SPACE_3D         3
#define PRESICION_FLOAT  4
#define PRESICION_DOUBLE 8

///

#define ANYCORE_ENABLE_GET_BUILD_ID                      ON

#define ANYCORE_ENABLE_LOAD_MODULE                       ON
#define ANYCORE_ENABLE_LOAD_BEHAVIOUR                    ON
#define ANYCORE_ENABLE_UNLOAD_BEHAVIOUR                  ON
#define ANYCORE_ENABLE_IMPORT_FUNCTION                   ON
#define ANYCORE_ENABLE_KILL_MODULE                       ON

#define ANYCORE_ENABLE_NEXT_ENTITY_ID                    ON
#define ANYCORE_ENABLE_IS_ENTITY_ALIVE                   ON
#define ANYCORE_ENABLE_IS_ENTITY_LOCKED                  ON

#define ANYCORE_ENABLE_NEXT_ENTITY_ID_BULK               ON
#define ANYCORE_ENABLE_IS_ENTITY_ALIVE_BULK              ON
#define ANYCORE_ENABLE_IS_ENTITY_LOCKED_BULK             ON

#define ANYCORE_ENABLE_CREATE_ENTITY                     ON
#define ANYCORE_ENABLE_RESTORE_ENTITY                    ON
#define ANYCORE_ENABLE_DESTROY_ENTITY                    ON

#define ANYCORE_ENABLE_LOCK_ENTITY                       ON
#define ANYCORE_ENABLE_UNLOCK_ENTITY                     ON

#define ANYCORE_ENABLE_GET_ACTIVE_CHUNK_COUNT            ON
#define ANYCORE_ENABLE_ALLOC_NEW_CHUNK                   ON

#define ANYCORE_ENABLE_CREATE_ENTITY_BULK                ON
#define ANYCORE_ENABLE_RESTORE_ENTITY_BULK               ON
#define ANYCORE_ENABLE_DESTROY_ENTITY_BULK               ON
#define ANYCORE_ENABLE_LOCK_ENTITY_BULK                  ON
#define ANYCORE_ENABLE_UNLOCK_ENTITY_BULK                ON

#define ANYCORE_ENABLE_DESTROY_ALL_ENTITIES              ON
#define ANYCORE_ENABLE_LOCK_ALL_ENTITIES                 ON
#define ANYCORE_ENABLE_UNLOCK_ALL_ENTITIES               ON

#define ANYCORE_ENABLE_ADD_MODEL                         ON
#define ANYCORE_ENABLE_SET_MODEL                         ON
#define ANYCORE_ENABLE_UPDATE_MODEL                      ON
#define ANYCORE_ENABLE_REMOVE_MODEL                      ON

#define ANYCORE_ENABLE_SET_TRANSFORM                     ON
#define ANYCORE_ENABLE_ADD_TRANSFORM                     ON
#define ANYCORE_ENABLE_GET_TRANSFORM                     ON

#define ANYCORE_ENABLE_SET_TRANSFORM_BULK                ON
#define ANYCORE_ENABLE_ADD_TRANSFORM_BULK                ON
#define ANYCORE_ENABLE_GET_TRANSFORM_BULK                ON

#define ANYCORE_ENABLE_SET_POSITION                      ON
#define ANYCORE_ENABLE_SET_ROTATION                      ON
#define ANYCORE_ENABLE_SET_SCALE                         ON
#define ANYCORE_ENABLE_GET_POSITION                      ON
#define ANYCORE_ENABLE_GET_ROTATION                      ON
#define ANYCORE_ENABLE_GET_SCALE                         ON
#define ANYCORE_ENABLE_ADD_POSITION                      ON
#define ANYCORE_ENABLE_ADD_ROTATION                      ON
#define ANYCORE_ENABLE_ADD_SCALE                         ON

#define ANYCORE_ENABLE_SET_POSITION_BULK                 ON
#define ANYCORE_ENABLE_SET_ROTATION_BULK                 ON
#define ANYCORE_ENABLE_SET_SCALE_BULK                    ON
#define ANYCORE_ENABLE_GET_POSITION_BULK                 ON
#define ANYCORE_ENABLE_GET_ROTATION_BULK                 ON
#define ANYCORE_ENABLE_GET_SCALE_BULK                    ON
#define ANYCORE_ENABLE_ADD_POSITION_BULK                 ON
#define ANYCORE_ENABLE_ADD_ROTATION_BULK                 ON
#define ANYCORE_ENABLE_ADD_SCALE_BULK                    ON

///

#define PRESICION_ PRESICION_FLOAT
#ifndef SPACE                 /* -DSPACE=SPACE_2D builds the 2D ANYCORE (compile.sh: ANYCORE_SPACE=2) */
#define SPACE      SPACE_3D
#endif

#if PRESICION_ == PRESICION_FLOAT
    #define PRESICION float
#elif PRESICION_ == PRESICION_DOUBLE
    #define PRESICION double
#endif

#if defined(_WIN32)
    /* Windows: zero-filled pages straight from the OS, like anonymous mmap. Failure = NULL. */
    #define ANYCORE_EXPORT __declspec(dllexport)

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #undef near   /* legacy empty macros of windows.h; the code uses these words as names */
    #undef far
    #define ANYCORE_mmap(size) VirtualAlloc(NULL, (size), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
    #define ANYCORE_munmap(ptr, size) ((void)(size), VirtualFree((ptr), 0, MEM_RELEASE))
    #define ANYCORE_MAP_FAILED NULL
#else
    #define ANYCORE_EXPORT __attribute__((visibility("default")))

    #include <sys/mman.h>
    #define ANYCORE_mmap(size) mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0)
    #define ANYCORE_munmap(ptr, size) munmap(ptr, size)
    #define ANYCORE_MAP_FAILED MAP_FAILED
#endif

#define ANYCORE_VERSION 0x01

#if SPACE == SPACE_3D
    #define AC_DIM_VAL 0x03
#elif SPACE == SPACE_2D
    #define AC_DIM_VAL 0x02
#endif

#if PRESICION_ == PRESICION_FLOAT
    #define AC_PREC_VAL 0x04
#elif PRESICION_ == PRESICION_DOUBLE
    #define AC_PREC_VAL 0x08
#endif

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    #define AC_ENDIAN_VAL 0x01
#else
    #define AC_ENDIAN_VAL 0x00
#endif

#define ANYCORE_BUILD_ID ((uint32_t)((AC_ENDIAN_VAL << 24) | (AC_PREC_VAL << 16) | (AC_DIM_VAL << 8) | ANYCORE_VERSION))

#endif // CONFIGURATION_H
