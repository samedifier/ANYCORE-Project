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

/*
 * The only place where ANYCORE talks to the operating system (besides ANYCORE_mmap in configuration.h):
 * threads, mutexes, condition variables, dynamic libraries and the monotonic clock.
 * Linux / POSIX: pthread + dlfcn + clock_gettime. Windows: Win32 (SRWLOCK, CONDITION_VARIABLE, LoadLibrary, QPC).
 */

#ifndef ANYCORE_PLATFORM_H
#define ANYCORE_PLATFORM_H

#include "configuration.h"
#include "primitives.h"

#if defined(_WIN32)

#include <stdio.h>

/* Thread entry point: declare with ANYCORE_THREAD_FN(name) and end with return ANYCORE_THREAD_RETURN. */
#define ANYCORE_THREAD_FN(name) DWORD WINAPI name(void* arg)
#define ANYCORE_THREAD_RETURN 0
typedef DWORD (WINAPI *ANYCORE_ThreadFn)(void*);

static inline bool ANYCORE_threadCreate(ANYCORE_Thread* t, ANYCORE_ThreadFn fn, void* arg) {
    *t = CreateThread(NULL, 0, fn, arg, 0, NULL);
    return *t != NULL;
}
static inline void ANYCORE_threadJoin(ANYCORE_Thread t) { WaitForSingleObject((HANDLE)t, INFINITE); CloseHandle((HANDLE)t); }

static inline void ANYCORE_mutexInit(ANYCORE_Mutex* m)    { InitializeSRWLock((PSRWLOCK)m); }
static inline void ANYCORE_mutexDestroy(ANYCORE_Mutex* m) { (void)m; }
static inline void ANYCORE_mutexLock(ANYCORE_Mutex* m)    { AcquireSRWLockExclusive((PSRWLOCK)m); }
static inline void ANYCORE_mutexUnlock(ANYCORE_Mutex* m)  { ReleaseSRWLockExclusive((PSRWLOCK)m); }

static inline void ANYCORE_condInit(ANYCORE_Cond* c)      { InitializeConditionVariable((PCONDITION_VARIABLE)c); }
static inline void ANYCORE_condDestroy(ANYCORE_Cond* c)   { (void)c; }
static inline void ANYCORE_condWait(ANYCORE_Cond* c, ANYCORE_Mutex* m) {
    SleepConditionVariableSRW((PCONDITION_VARIABLE)c, (PSRWLOCK)m, INFINITE, 0);
}
static inline void ANYCORE_condSignal(ANYCORE_Cond* c)    { WakeConditionVariable((PCONDITION_VARIABLE)c); }
static inline void ANYCORE_condBroadcast(ANYCORE_Cond* c) { WakeAllConditionVariable((PCONDITION_VARIABLE)c); }

static inline void* ANYCORE_dlopen(const char* path)            { return (void*)LoadLibraryA(path); }
static inline void* ANYCORE_dlsym(void* lib, const char* name)  { return (void*)GetProcAddress((HMODULE)lib, name); }
static inline int   ANYCORE_dlclose(void* lib)                  { return FreeLibrary((HMODULE)lib) ? 0 : -1; }
static inline const char* ANYCORE_dlerror(void) {
    static char text[256];
    DWORD code = GetLastError();
    DWORD n = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, text,
                             sizeof(text), NULL);
    if (n == 0) { snprintf(text, sizeof(text), "error %lu", (unsigned long)code); }
    while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r' || text[n - 1] == ' ')) { text[--n] = 0; }
    return text;
}

/* Monotonic clock in nanoseconds. */
static inline uint64_t ANYCORE_nowNs(void) {
    static LARGE_INTEGER freq;
    if (freq.QuadPart == 0) { QueryPerformanceFrequency(&freq); }
    LARGE_INTEGER c; QueryPerformanceCounter(&c);
    uint64_t f = (uint64_t)freq.QuadPart, v = (uint64_t)c.QuadPart;
    return (v / f) * 1000000000ULL + (v % f) * 1000000000ULL / f;
}

#else

#include <dlfcn.h>
#include <time.h>

#define ANYCORE_THREAD_FN(name) void* name(void* arg)
#define ANYCORE_THREAD_RETURN NULL
typedef void* (*ANYCORE_ThreadFn)(void*);

static inline bool ANYCORE_threadCreate(ANYCORE_Thread* t, ANYCORE_ThreadFn fn, void* arg) {
    return pthread_create(t, NULL, fn, arg) == 0;
}
static inline void ANYCORE_threadJoin(ANYCORE_Thread t) { pthread_join(t, NULL); }

static inline void ANYCORE_mutexInit(ANYCORE_Mutex* m)    { pthread_mutex_init(m, NULL); }
static inline void ANYCORE_mutexDestroy(ANYCORE_Mutex* m) { pthread_mutex_destroy(m); }
static inline void ANYCORE_mutexLock(ANYCORE_Mutex* m)    { pthread_mutex_lock(m); }
static inline void ANYCORE_mutexUnlock(ANYCORE_Mutex* m)  { pthread_mutex_unlock(m); }

static inline void ANYCORE_condInit(ANYCORE_Cond* c)      { pthread_cond_init(c, NULL); }
static inline void ANYCORE_condDestroy(ANYCORE_Cond* c)   { pthread_cond_destroy(c); }
static inline void ANYCORE_condWait(ANYCORE_Cond* c, ANYCORE_Mutex* m) { pthread_cond_wait(c, m); }
static inline void ANYCORE_condSignal(ANYCORE_Cond* c)    { pthread_cond_signal(c); }
static inline void ANYCORE_condBroadcast(ANYCORE_Cond* c) { pthread_cond_broadcast(c); }

static inline void* ANYCORE_dlopen(const char* path)            { return dlopen(path, RTLD_NOW); }
static inline void* ANYCORE_dlsym(void* lib, const char* name)  { return dlsym(lib, name); }
static inline int   ANYCORE_dlclose(void* lib)                  { return dlclose(lib); }
static inline const char* ANYCORE_dlerror(void)                 { return dlerror(); }

/* Monotonic clock in nanoseconds. */
static inline uint64_t ANYCORE_nowNs(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}

#endif

#endif // ANYCORE_PLATFORM_H
