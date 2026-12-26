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

#include "anycore_app_manager_utils.h"
#include "anycore_scene_manager_utils.h"
#include "anycore_utils.h"
#include <stdio.h>

/*
 * Every call into a module (start, loop, clean) runs on the module's own thread: a module may keep thread-bound
 * state (a Win32 window only gets its messages on the thread that made it; GL / COM / TLS likewise). The main
 * thread hands out commands and waits for start and clean, so the order is the same as before: inject + start of
 * each module, then the app's starts; clean after the last frame. MODULE_INDEPENDENT modules loop freely between
 * their start and clean.
 */
#define ANYCORE_MODULE_COMMAND_START 1
#define ANYCORE_MODULE_COMMAND_LOOP  2
#define ANYCORE_MODULE_COMMAND_CLEAN 3

ANYCORE_THREAD_FN(ANYCORE_moduleWorker) {
    Module* m = (Module*)arg;

    while (m->running) {
        ANYCORE_mutexLock(&m->runMutex);
        while (!m->readyToWork && m->running) {
            ANYCORE_condWait(&m->runCond, &m->runMutex);
        }

        if (!m->readyToWork) {   /* killed */
            ANYCORE_mutexUnlock(&m->runMutex);
            break;
        }

        const uint8_t command = m->command;
        m->readyToWork = false;
        ANYCORE_mutexUnlock(&m->runMutex);

        if      (command == ANYCORE_MODULE_COMMAND_START) { if (m->start) { m->start(ANYCORE_BUILD_ID); } }
        else if (command == ANYCORE_MODULE_COMMAND_LOOP)  { if (m->loop)  { m->loop(); } }
        else if (command == ANYCORE_MODULE_COMMAND_CLEAN) { if (m->clean) { m->clean(); } }

        ANYCORE_mutexLock(&m->doneMutex);
        m->isDone = true;
        ANYCORE_condSignal(&m->doneCond);
        ANYCORE_mutexUnlock(&m->doneMutex);

        if (command == ANYCORE_MODULE_COMMAND_CLEAN) { break; }

        /* Independent: loops on its own until the next command (clean) or a kill. */
        if (command == ANYCORE_MODULE_COMMAND_START && m->type == MODULE_INDEPENDENT) {
            while (__atomic_load_n(&m->running, __ATOMIC_ACQUIRE) && !__atomic_load_n(&m->readyToWork, __ATOMIC_ACQUIRE)) {
                if (m->loop) { m->loop(); }
            }
        }
    }

    return ANYCORE_THREAD_RETURN;
}

/* Gives the module's thread a command; wait = until it has run. */
static void ANYCORE_moduleCommand(Module* m, uint8_t command, bool wait) {
    ANYCORE_mutexLock(&m->doneMutex);
    m->isDone = false;
    ANYCORE_mutexUnlock(&m->doneMutex);

    ANYCORE_mutexLock(&m->runMutex);
    m->command = command;
    __atomic_store_n(&m->readyToWork, true, __ATOMIC_RELEASE);
    ANYCORE_condSignal(&m->runCond);
    ANYCORE_mutexUnlock(&m->runMutex);

    if (!wait) { return; }
    ANYCORE_mutexLock(&m->doneMutex);
    while (!m->isDone) { ANYCORE_condWait(&m->doneCond, &m->doneMutex); }
    ANYCORE_mutexUnlock(&m->doneMutex);
}

ANYCORE_RESULT initAppManager(ANYCORE* anycore, uint16_t startCapacity, uint16_t loopCapacity, uint16_t moduleCapacity) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_AppManager* am = &anycore->appManager;

    uint32_t prec1 = startCapacity  * sizeof(void*);
    uint32_t prec2 = loopCapacity   * sizeof(void*);
    uint32_t prec3 = moduleCapacity * sizeof(Module);

    void (**starts)(void*) = ANYCORE_mmap(prec1);
    void (**loops)(void*, const double) = ANYCORE_mmap(prec2);
    Module* modules = ANYCORE_mmap(prec3);

    if (starts == ANYCORE_MAP_FAILED || loops == ANYCORE_MAP_FAILED || modules == ANYCORE_MAP_FAILED) {
        if (starts  != ANYCORE_MAP_FAILED) { ANYCORE_munmap(starts,  prec1); }
        if (loops   != ANYCORE_MAP_FAILED) { ANYCORE_munmap(loops,   prec2); }
        if (modules != ANYCORE_MAP_FAILED) { ANYCORE_munmap(modules, prec3); }
        return ANYCORE_ERR_ALLOC_FAILED;
    }

    am->Starts         = starts;
    am->Loops          = loops;
    am->modules        = modules;
    am->startCapacity  = startCapacity;
    am->loopCapacity   = loopCapacity;
    am->moduleCapacity = moduleCapacity;
    am->startCount     = 0;
    am->loopCount      = 0;
    am->moduleCount    = 0;
    am->isAppRunning   = false;
    am->hasStarted     = false;

    return ANYCORE_SUCCESS;
}

static void ANYCORE_freeAppManager(ANYCORE* anycore) {
    if (anycore == NULL) { return; }
    ANYCORE_AppManager* am = &anycore->appManager;

    for (int32_t i = (int32_t)am->moduleCount - 1; i >= 0; i--) {
        #if ANYCORE_ENABLE_KILL_MODULE
        ANYCORE_killModule(anycore, (uint32_t)i);
        #endif
    }

    if (am->Starts)  { ANYCORE_munmap(am->Starts,  am->startCapacity  * sizeof(void*));  }
    if (am->Loops)   { ANYCORE_munmap(am->Loops,   am->loopCapacity   * sizeof(void*));  }
    if (am->modules) { ANYCORE_munmap(am->modules, am->moduleCapacity * sizeof(Module)); }

    am->Starts = NULL;
    am->Loops = NULL;
    am->modules = NULL;
    am->startCount = 0;
    am->loopCount = 0;
    am->moduleCount = 0;
}

#if ANYCORE_ENABLE_IMPORT_FUNCTION
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_importFunction(void* libHandle, const char* functionName, void** outFunction) {
    if (!libHandle || !functionName || !outFunction) { return ANYCORE_ERR_NULL_POINTER; }

    *outFunction = ANYCORE_dlsym(libHandle, functionName);
    if (!*outFunction) { return ANYCORE_ERR_SYMBOL_IMPORT_FAILED; }
    
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_LOAD_MODULE
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_loadModule(ANYCORE* anycore, const char* path, ModuleType type, double interval, void** outLibHandle) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_AppManager* am = &anycore->appManager;

    if (am->hasStarted) { printf("[ANYCORE] module load error : modules cannot be loaded after run\n"); return ANYCORE_ERR_MODULE_LOAD_FAILED; }
    if (am->moduleCount >= am->moduleCapacity) { return ANYCORE_ERR_CAPACITY_REACHED; }

    Module* m = &am->modules[am->moduleCount];

    m->libHandle = ANYCORE_dlopen(path);
    if (!m->libHandle) { printf("[ANYCORE] module load error : %s\n", ANYCORE_dlerror()); return ANYCORE_ERR_MODULE_LOAD_FAILED; }

    m->type        = type;
    m->running     = true;
    m->readyToWork = false;
    m->command     = 0;
    m->isDone      = false;
    m->interval    = interval;
    m->lastTick    = 0;

    ANYCORE_mutexInit(&m->runMutex);
    ANYCORE_condInit(&m->runCond);
    ANYCORE_mutexInit(&m->doneMutex);
    ANYCORE_condInit(&m->doneCond);

    ANYCORE_importFunction(m->libHandle, "start",        (void**)&m->start);
    ANYCORE_importFunction(m->libHandle, "loop",         (void**)&m->loop);
    ANYCORE_importFunction(m->libHandle, "injectStream", (void**)&m->injectStream);
    ANYCORE_importFunction(m->libHandle, "clean",        (void**)&m->clean);

    ANYCORE_threadCreate(&m->thread, ANYCORE_moduleWorker, m);

    if (outLibHandle) { *outLibHandle = m->libHandle; }

    am->moduleCount++;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_LOAD_BEHAVIOUR
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_loadBehaviour(const char* path, Behaviour* outBehaviour) {
    if (!path || !outBehaviour) { return ANYCORE_ERR_NULL_POINTER; }

    void* handle = ANYCORE_dlopen(path);
    if (!handle) { 
        const char* error = ANYCORE_dlerror();
        fprintf(stderr, "[ANYCORE] behaviour load error: %s\n", error ? error : "Unknown error");
        return ANYCORE_ERR_BEHAVIOUR_LOAD_FAILED; }

    *outBehaviour = (Behaviour)handle;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_UNLOAD_BEHAVIOUR
ANYCORE_EXPORT int ANYCORE_unloadBehaviour(void* libHandle) {
    if (!libHandle) { return 0; }
    if (ANYCORE_dlclose(libHandle) != 0) { return -1; }
    return 0;
}
#endif

ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_pushStart(ANYCORE* anycore, void (*startFn)(void*)) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_AppManager* am = &anycore->appManager;
    if (am->startCount >= am->startCapacity) { return ANYCORE_ERR_CAPACITY_REACHED; }
    am->Starts[am->startCount++] = startFn;
    return ANYCORE_SUCCESS;
}

ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_pushLoop(ANYCORE* anycore, void (*loopFn)(void*, double)) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_AppManager* am = &anycore->appManager;
    if (am->loopCount >= am->loopCapacity) { return ANYCORE_ERR_CAPACITY_REACHED; }
    am->Loops[am->loopCount++] = loopFn;
    return ANYCORE_SUCCESS;
}

ANYCORE_EXPORT void ANYCORE_run(ANYCORE* anycore) {
    if (anycore == NULL) { return; }
    ANYCORE_AppManager* am = &anycore->appManager;

    am->isAppRunning = true;
    am->hasStarted   = true;

    VertexManager_UpdateExportStream(anycore, &am->stream);
    for (uint32_t i = 0; i < am->moduleCount; i++) {
        Module* m = &am->modules[i];
        if (!m->libHandle) { continue; }   /* killed */

        if (m->injectStream) { m->injectStream(&am->stream); }
        ANYCORE_moduleCommand(m, ANYCORE_MODULE_COMMAND_START, true);
    }

    for (uint32_t i = 0; i < am->startCount; i++) {      
        if (am->Starts[i]) { ((void (*)(ANYCORE*))am->Starts[i])(anycore); }
    }
    
    while (am->isAppRunning) {
        double dt = am->stream.deltaTime;
        for (uint32_t i = 0; i < am->loopCount; i++) {
            if (am->Loops[i]) { ((void (*)(ANYCORE*, double))am->Loops[i])(anycore, dt); }
        }

        VertexManager_UpdateExportStream(anycore, &am->stream);

        for (uint32_t i = 0; i < am->moduleCount; i++) {
            Module* m = &am->modules[i];
            if (!m->libHandle) { continue; }

            if (m->injectStream) { m->injectStream(&am->stream); }
            if (m->type == MODULE_INDEPENDENT) { continue; }

            bool shouldRun = (m->type == MODULE_MANDATORY);
            if (m->type == MODULE_TIMED) {
                if (am->stream.elapsed - m->lastTick >= m->interval) {
                    shouldRun    = true;
                    m->lastTick  = am->stream.elapsed;
                }
            }

            if (shouldRun) {
                ANYCORE_moduleCommand(m, ANYCORE_MODULE_COMMAND_LOOP, false);
            } else {
                ANYCORE_mutexLock(&m->doneMutex);
                m->isDone = true;
                ANYCORE_mutexUnlock(&m->doneMutex);
            }
        }

        for (uint32_t i = 0; i < am->moduleCount; i++) {
            Module* m = &am->modules[i];
            if (!m->libHandle || m->type == MODULE_INDEPENDENT) { continue; }

            ANYCORE_mutexLock(&m->doneMutex);
            while (!m->isDone) { ANYCORE_condWait(&m->doneCond, &m->doneMutex); }
            ANYCORE_mutexUnlock(&m->doneMutex);
        }

        clearDirtyFrame(&anycore->transformManager,   anycore->sceneManager.chunkcount);
        clearModelDirtyFrame(&anycore->vertexManager, (anycore->vertexManager.modelCount + CHUNKSIZE - 1) >> CHUNKSHIFT);
        anycore->timeManager.frame++;
    }

    for (uint32_t i = 0; i < am->moduleCount; i++) {
        if (!am->modules[i].libHandle) { continue; }
        ANYCORE_moduleCommand(&am->modules[i], ANYCORE_MODULE_COMMAND_CLEAN, true);
    }

    ANYCORE_freeAppManager(anycore);
    freeANYCORE(anycore);
}

#if ANYCORE_ENABLE_KILL_MODULE
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_killModule(ANYCORE* anycore, uint32_t index) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_AppManager* am = &anycore->appManager;
    if (index >= am->moduleCount) { return ANYCORE_ERR_INVALID_INDEX; }

    Module* m = &am->modules[index];
    if (!m->libHandle) { return ANYCORE_ERR_INVALID_INDEX; }   /* already killed */

    m->running = false;
    ANYCORE_mutexLock(&m->runMutex);
    ANYCORE_condSignal(&m->runCond);
    ANYCORE_mutexUnlock(&m->runMutex);

    ANYCORE_threadJoin(m->thread);

    ANYCORE_mutexDestroy(&m->runMutex);
    ANYCORE_condDestroy(&m->runCond);
    ANYCORE_mutexDestroy(&m->doneMutex);
    ANYCORE_condDestroy(&m->doneCond);

    if (m->libHandle) {
        ANYCORE_dlclose(m->libHandle);
        m->libHandle = NULL;
    }

    return ANYCORE_SUCCESS;
}
#endif

ANYCORE_EXPORT void ANYCORE_shutdown(ANYCORE* anycore) {
    if (!anycore || !anycore->isinitalized) { return; }
    anycore->appManager.isAppRunning = false;
}
