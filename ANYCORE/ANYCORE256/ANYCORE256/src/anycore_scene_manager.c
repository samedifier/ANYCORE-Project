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

#include "anycore_scene_manager_utils.h"
#include "anycore_transform_manager_utils.h"

#if ANYCORE_ENABLE_NEXT_ENTITY_ID
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_nextEntityID(ANYCORE* anycore, EntityID* nextEntityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (nextEntityID == NULL) { return ANYCORE_ERR_NULL_POINTER; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t ufscsize = sm->ufscsize;
    if (ufscsize == 0) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t chunk = sm->usablefsc[ufscsize - 1];
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    uint32_t idx  = sm->fssize[chunk] - 1;
    uint32_t slot = sc->freeSlots[idx];
    
    *nextEntityID = (EntityID){
        .slot       = (chunk << CHUNKSHIFT) | slot,
        .generation = sc->generations[slot] + 1
    };

    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_IS_ENTITY_ALIVE
ANYCORE_EXPORT bool ANYCORE_isEntityAlive(ANYCORE* anycore, const EntityID entityID) {
    if (anycore == NULL) { return false; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t page = entityID.slot >> CHUNKSHIFT;
    if (page >= sm->chunkcount) { return false; }

    ANYCORE_SceneChunk* sc = &sm->sceneChunks[page];
    uint32_t slot = entityID.slot & CHUNKMASK;

    return ((sc->validFlags[slot >> 5] & (1u << (slot & 31))) &&
            (sc->generations[slot] == entityID.generation));
}
#endif

#if ANYCORE_ENABLE_IS_ENTITY_LOCKED
ANYCORE_EXPORT bool ANYCORE_isEntityLocked(ANYCORE* anycore, const EntityID entityID) {
    if (anycore == NULL) { return false; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t page = entityID.slot >> CHUNKSHIFT;
    if (page >= sm->chunkcount) { return false; }

    ANYCORE_SceneChunk* sc = &sm->sceneChunks[page];
    uint32_t slot = entityID.slot & CHUNKMASK;

    if (sc->generations[slot] != entityID.generation) { return false; }    
    return (sc->lockFlags[slot >> 5] & (1u << (slot & 31)));
}
#endif

#if ANYCORE_ENABLE_NEXT_ENTITY_ID_BULK
ANYCORE_EXPORT uint32_t ANYCORE_nextEntityIDBulk(ANYCORE* anycore, EntityID* nextEntityIDs, uint32_t count) {
    if (anycore == NULL || nextEntityIDs == NULL || count == 0) { return 0; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_SceneChunk* restrict asc = sm->sceneChunks;

    uint32_t outcount = 0;
    for (uint32_t i = sm->ufscsize; i > 0 && outcount < count; i--) {
        uint32_t chunk = sm->usablefsc[i - 1];
        ANYCORE_SceneChunk* restrict sc = &asc[chunk];

        uint32_t fssize = sm->fssize[chunk];

        for (uint32_t j = fssize; j > 0 && outcount < count; j--) {
            uint32_t slot = sc->freeSlots[j - 1];

            nextEntityIDs[outcount++] = (EntityID) {
                .slot = (chunk << CHUNKSHIFT) | slot,
                .generation = sc->generations[slot] + 1
            };
        }
    }

    return outcount;
}
#endif

#if ANYCORE_ENABLE_IS_ENTITY_ALIVE_BULK
ANYCORE_EXPORT uint32_t ANYCORE_isEntityAliveBulk(ANYCORE* anycore, const EntityID* entityIDs, bool* results, uint32_t count) {
    if (anycore == NULL || entityIDs == NULL || results == NULL) { return 0; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_SceneChunk* restrict asc = sm->sceneChunks;

    uint32_t chunkcount = sm->chunkcount;

    for (uint32_t i = 0; i < count; i++) {
        const EntityID entityID = entityIDs[i];

        const uint32_t chunk = entityID.slot >> CHUNKSHIFT;
        const uint32_t slot = entityID.slot & CHUNKMASK;

        if (chunk >= chunkcount) {
            results[i] = false;
            continue;
        }

        ANYCORE_SceneChunk* restrict sc = &asc[chunk];

        const uint32_t wordindx = slot >> 5;
        const uint32_t mask = 1u << (slot & 31);

        results[i] = ((sc->validFlags[wordindx] & mask) && (sc->generations[slot] == entityID.generation));
    }

    return count;
}
#endif

#if ANYCORE_ENABLE_IS_ENTITY_LOCKED_BULK
ANYCORE_EXPORT uint32_t ANYCORE_isEntityLockedBulk(ANYCORE* anycore, const EntityID* entityIDs, bool* results, uint32_t count) {
    if (anycore == NULL || entityIDs == NULL || results == NULL) { return 0; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_SceneChunk* restrict asc = sm->sceneChunks;

    uint32_t chunkcount = sm->chunkcount;

    for (uint32_t i = 0; i < count; i++) {
        const EntityID entityID = entityIDs[i];

        const uint32_t chunk = entityID.slot >> CHUNKSHIFT;
        const uint32_t slot = entityID.slot & CHUNKMASK;

        if (chunk >= chunkcount) {
            results[i] = false;
            continue;
        }

        ANYCORE_SceneChunk* restrict sc = &asc[chunk];

        if (sc->generations[slot] != entityID.generation) {
            results[i] = false;
            continue;
        }

        const uint32_t wordindx = slot >> 5;
        const uint32_t mask = 1u << (slot & 31);

        results[i] = (sc->lockFlags[wordindx] & mask) != 0;
    }

    return count;
}
#endif

#if ANYCORE_ENABLE_ALLOC_NEW_CHUNK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_allocNewChunk(ANYCORE* anycore) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }

    ANYCORE_SceneManager* sm = &anycore->sceneManager;
    if (sm->chunkcount >= sm->chunkCountLimit) { return ANYCORE_ERR_CHUNK_LIMIT; }

    const uint32_t chunk = sm->chunkcount;

    const uint32_t prec1 = CHUNKSIZE * sizeof(uint16_t);
    const uint32_t prec2 = 0x800 * sizeof(uint32_t);

    uint16_t* gen = ANYCORE_mmap(prec1);
    uint16_t* fs  = ANYCORE_mmap(prec1);
    uint32_t* vf  = ANYCORE_mmap(prec2);
    uint32_t* lf  = ANYCORE_mmap(prec2);

    if (gen == ANYCORE_MAP_FAILED || fs == ANYCORE_MAP_FAILED || vf == ANYCORE_MAP_FAILED || lf == ANYCORE_MAP_FAILED) {
        if (gen != ANYCORE_MAP_FAILED) { ANYCORE_munmap(gen, prec1); }
        if (fs != ANYCORE_MAP_FAILED)  { ANYCORE_munmap(fs,  prec1); }
        if (vf != ANYCORE_MAP_FAILED)  { ANYCORE_munmap(vf,  prec2); }
        if (lf != ANYCORE_MAP_FAILED)  { ANYCORE_munmap(lf,  prec2); }

        return ANYCORE_ERR_ALLOC_FAILED;
    }

    for (uint32_t j = 0; j < CHUNKSIZE; ++j) { fs[j] = (uint16_t)j; gen[j] = 0; }

    ANYCORE_RESULT vmresult = VertexManager_onGrow(anycore, chunk);
    if (vmresult != ANYCORE_SUCCESS) {
        ANYCORE_munmap(gen, prec1);
        ANYCORE_munmap(fs,  prec1);
        ANYCORE_munmap(vf,  prec2);
        ANYCORE_munmap(lf,  prec2);
        return ANYCORE_ERR_ALLOC_FAILED;
    }

    ANYCORE_RESULT tmresult = TransformManager_onGrow(anycore, chunk);
    if (tmresult != ANYCORE_SUCCESS) {
        VertexManager_onRollback(anycore, chunk);
        ANYCORE_munmap(gen, prec1);
        ANYCORE_munmap(fs,  prec1);
        ANYCORE_munmap(vf,  prec2);
        ANYCORE_munmap(lf,  prec2);
        return ANYCORE_ERR_ALLOC_FAILED;
    }

    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    sc->generations = gen;
    sc->freeSlots   = fs;
    sc->validFlags  = vf;
    sc->lockFlags   = lf;

    sm->fssize[chunk]   = CHUNKSIZE;
    sm->isusable[chunk] = 1;

    sm->usablefsc[sm->ufscsize++] = chunk;
    sm->chunkcount++;

    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_CREATE_ENTITY
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_createEntity(ANYCORE* anycore, const ModelID modelID, EntityID* outEntityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }

    ANYCORE_SceneManager* sm = &anycore->sceneManager;
    ANYCORE_TransformManager* ttm = &anycore->transformManager;

    uint32_t ufscsize = sm->ufscsize;
    if (ufscsize == 0) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t chunk = sm->usablefsc[ufscsize - 1];
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];
    ANYCORE_DirtyChunk* dc = &ttm->dirtyChunks[chunk];

    uint32_t idx  = --sm->fssize[chunk];
    uint32_t slot = sc->freeSlots[idx];

    uint32_t wordindx = slot >> 5;
    uint32_t mask     = 1u << (slot & 31);

    sc->validFlags[wordindx] |= mask;

    if (sm->fssize[chunk] == 0) {
        sm->isusable[chunk] = 0;
        sm->ufscsize--;
    }

    sm->dsize++;

#if SPACE == SPACE_2D
    #if PRESICION_ == PRESICION_FLOAT
        ANYCORE_Transform2Df* tc = ttm->transformChunks[chunk];
    #elif PRESICION_ == PRESICION_DOUBLE
        ANYCORE_Transform2Dd* tc = ttm->transformChunks[chunk];
    #endif
#elif SPACE == SPACE_3D
    #if PRESICION_ == PRESICION_FLOAT
        ANYCORE_Transform3Df* tc = ttm->transformChunks[chunk];
    #elif PRESICION_ == PRESICION_DOUBLE
        ANYCORE_Transform3Dd* tc = ttm->transformChunks[chunk];
    #endif
#endif

#if SPACE == SPACE_2D
    tc[slot] = (typeof(tc[slot])) {
        .posx = (PRESICION)0,
        .posy = (PRESICION)0,
        .rotz = (PRESICION)0,
        .scax = (PRESICION)1,
        .scay = (PRESICION)1
    };
#elif SPACE == SPACE_3D
    tc[slot] = (typeof(tc[slot])) {
        .posx = (PRESICION)0,
        .posy = (PRESICION)0,
        .posz = (PRESICION)0,
        .rotx = (PRESICION)0,
        .roty = (PRESICION)0,
        .rotz = (PRESICION)0,
        .scax = (PRESICION)1,
        .scay = (PRESICION)1,
        .scaz = (PRESICION)1
    };
#endif

    anycore->vertexManager.instanceChunks[chunk].instances[slot] = modelID;

    ID32 outslot = (chunk << CHUNKSHIFT) | slot;
    ID16 outgeneration = ++sc->generations[slot];

    if (outEntityID) {
        *outEntityID = (EntityID){
            .slot = outslot,
            .generation = outgeneration
        };
    }

    markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
    markCreateFlag(dc, wordindx, mask, 1);
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_RESTORE_ENTITY
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_restoreEntity(ANYCORE* anycore, EntityID* outEntityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t ufscsize = sm->ufscsize;
    if (ufscsize == 0) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t chunk = sm->usablefsc[ufscsize - 1];
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    uint32_t idx  = --sm->fssize[chunk];
    uint32_t slot = sc->freeSlots[idx];

    uint32_t wordindx = slot >> 5;
    uint32_t mask     = 1u << (slot & 31);

    sc->validFlags[wordindx] |= mask;

    if (sm->fssize[chunk] == 0) {
        sm->isusable[chunk] = 0;
        sm->ufscsize--;
    }

    sm->dsize++;

    if (outEntityID) {
        *outEntityID = (EntityID){
            .slot = (chunk << CHUNKSHIFT) | slot,
            .generation = sc->generations[slot]
        };
    }

    ANYCORE_TransformManager* ttm = &anycore->transformManager;
    ANYCORE_DirtyChunk* dc = &ttm->dirtyChunks[chunk];

    markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_DESTROY_ENTITY
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_destroyEntity(ANYCORE* anycore, const EntityID entityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t chunk    = entityID.slot >> CHUNKSHIFT;
    uint32_t slot     = entityID.slot &  CHUNKMASK;
    uint32_t mask     = 1u << (slot & 31);
    uint32_t wordindx = slot >> 5;

    if (chunk >= sm->chunkcount) { return ANYCORE_ERR_ENTITY_DEAD; }
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    if (!((sc->validFlags[wordindx] & mask) &&
        (sc->generations[slot] == entityID.generation))) { return ANYCORE_ERR_ENTITY_DEAD; }

    if (sc->lockFlags[wordindx] & mask) { return ANYCORE_ERR_ENTITY_LOCKED; }

    sc->validFlags[wordindx] &= ~mask;
    sc->lockFlags[wordindx]  &= ~mask;
    sc->freeSlots[sm->fssize[chunk]++] = slot;

    if (sm->isusable[chunk] != 1) {
        sm->usablefsc[sm->ufscsize++] = chunk;
        sm->isusable[chunk] = 1;
    }

    sm->dsize--;

    ANYCORE_TransformManager* ttm = &anycore->transformManager;
    ANYCORE_DirtyChunk* dc = &ttm->dirtyChunks[chunk];

    markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
    markCreateFlag(dc, wordindx, mask, 0);
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_LOCK_ENTITY
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_lockEntity(ANYCORE* anycore, const EntityID entityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t chunk    = entityID.slot >> CHUNKSHIFT;
    uint32_t slot     = entityID.slot &  CHUNKMASK;
    uint32_t mask     = 1u << (slot & 31);
    uint32_t wordindx = slot >> 5;

    if (chunk >= sm->chunkcount) { return ANYCORE_ERR_ENTITY_DEAD; }
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    if (!((sc->validFlags[wordindx] & mask) &&
    (sc->generations[slot] == entityID.generation))) { return ANYCORE_ERR_ENTITY_DEAD; }

    sc->lockFlags[wordindx] |= mask;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_UNLOCK_ENTITY
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_unlockEntity(ANYCORE* anycore, const EntityID entityID) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    uint32_t chunk    = entityID.slot >> CHUNKSHIFT;
    uint32_t slot     = entityID.slot &  CHUNKMASK;
    uint32_t mask     = 1u << (slot & 31);
    uint32_t wordindx = slot >> 5;

    if (chunk >= sm->chunkcount) { return ANYCORE_ERR_ENTITY_DEAD; }
    ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];

    if (!((sc->validFlags[wordindx] & mask) &&
    (sc->generations[slot] == entityID.generation))) { return ANYCORE_ERR_ENTITY_DEAD; }

    sc->lockFlags[wordindx] &= ~mask;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_CREATE_ENTITY_BULK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_createEntityBulk(ANYCORE* anycore, const ModelID modelID, EntityID* outEntityIDs, uint32_t count) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (count == 0) { return ANYCORE_SUCCESS; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_TransformManager* restrict ttm = &anycore->transformManager;

    uint32_t ufscsize = sm->ufscsize;
    if (ufscsize == 0) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t totalfs = 0;
    for (uint32_t i = 0; i < ufscsize; i++) { totalfs += sm->fssize[sm->usablefsc[i]]; }
    if (totalfs < count) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t chunk = sm->usablefsc[ufscsize - 1];
    ANYCORE_SceneChunk* restrict sc = &sm->sceneChunks[chunk];

#if SPACE == SPACE_2D
    #if PRESICION_ == PRESICION_FLOAT
        ANYCORE_Transform2Df* restrict tc = ttm->transformChunks[chunk];
    #elif PRESICION_ == PRESICION_DOUBLE
        ANYCORE_Transform2Dd* restrict tc = ttm->transformChunks[chunk];
    #endif
#elif SPACE == SPACE_3D
    #if PRESICION_ == PRESICION_FLOAT
        ANYCORE_Transform3Df* restrict tc = ttm->transformChunks[chunk];
    #elif PRESICION_ == PRESICION_DOUBLE
        ANYCORE_Transform3Dd* restrict tc = ttm->transformChunks[chunk];
    #endif
#endif

    for (uint32_t i = 0; i < count; i++) {
        uint32_t currentChunk = sm->usablefsc[sm->ufscsize - 1];
        if (chunk != currentChunk) {
            chunk = currentChunk;
            sc = &sm->sceneChunks[chunk];
            tc = ttm->transformChunks[chunk];
        }

        ANYCORE_DirtyChunk* restrict dc = &ttm->dirtyChunks[chunk];

        uint32_t idx = --sm->fssize[chunk];
        uint32_t slot = sc->freeSlots[idx];

        uint32_t wordindx = slot >> 5;
        uint32_t mask = 1u << (slot & 31);

        sc->validFlags[wordindx] |= mask;

        if (sm->fssize[chunk] == 0) {
            sm->isusable[chunk] = 0;
            sm->ufscsize--;
        }

#if SPACE == SPACE_2D
        #if PRESICION_ == PRESICION_FLOAT
            tc[slot] = (ANYCORE_Transform2Df) {
                .posx = (PRESICION)0,
                .posy = (PRESICION)0,
                .rotz = (PRESICION)0,
                .scax = (PRESICION)1,
                .scay = (PRESICION)1
            };
        #elif PRESICION_ == PRESICION_DOUBLE
            tc[slot] = (ANYCORE_Transform2Dd) {
                .posx = (PRESICION)0,
                .posy = (PRESICION)0,
                .rotz = (PRESICION)0,
                .scax = (PRESICION)1,
                .scay = (PRESICION)1
            };
        #endif
#elif SPACE == SPACE_3D
        #if PRESICION_ == PRESICION_FLOAT
            tc[slot] = (ANYCORE_Transform3Df) {
                .posx = (PRESICION)0,
                .posy = (PRESICION)0,
                .posz = (PRESICION)0,
                .rotx = (PRESICION)0,
                .roty = (PRESICION)0,
                .rotz = (PRESICION)0,
                .scax = (PRESICION)1,
                .scay = (PRESICION)1,
                .scaz = (PRESICION)1
            };
        #elif PRESICION_ == PRESICION_DOUBLE
            tc[slot] = (ANYCORE_Transform3Dd) {
                .posx = (PRESICION)0,
                .posy = (PRESICION)0,
                .posz = (PRESICION)0,
                .rotx = (PRESICION)0,
                .roty = (PRESICION)0,
                .rotz = (PRESICION)0,
                .scax = (PRESICION)1,
                .scay = (PRESICION)1,
                .scaz = (PRESICION)1
            };
        #endif
#endif

        anycore->vertexManager.instanceChunks[chunk].instances[slot] = modelID;

        ID32 outslot = (chunk << CHUNKSHIFT) | slot;
        ID16 outgeneration = ++sc->generations[slot];

        if (outEntityIDs) {
            outEntityIDs[i] = (EntityID) {
                .slot = outslot,
                .generation = outgeneration
            };
        }

        markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
        markCreateFlag(dc, wordindx, mask, 1);
    }

    sm->dsize += count;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_RESTORE_ENTITY_BULK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_restoreEntityBulk(ANYCORE* anycore, EntityID* outEntityIDs, uint32_t count) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (count == 0) { return ANYCORE_SUCCESS; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_TransformManager* restrict ttm = &anycore->transformManager;

    uint32_t ufscsize = sm->ufscsize;
    if (ufscsize == 0) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t totalfs = 0;
    for (uint32_t i = 0; i < ufscsize; i++) { totalfs += sm->fssize[sm->usablefsc[i]]; }
    if (totalfs < count) { return ANYCORE_ERR_FREE_SLOT_NOT_FOUND; }

    uint32_t chunk = sm->usablefsc[ufscsize - 1];
    ANYCORE_SceneChunk* restrict sc = &sm->sceneChunks[chunk];

    for (uint32_t i = 0; i < count; i++) {
        uint32_t currentChunk = sm->usablefsc[sm->ufscsize - 1];

        if (chunk != currentChunk) {
            chunk = currentChunk;
            sc = &sm->sceneChunks[chunk];
        }

        ANYCORE_DirtyChunk* restrict dc = &ttm->dirtyChunks[chunk];

        uint32_t idx = --sm->fssize[chunk];
        uint32_t slot = sc->freeSlots[idx];

        uint32_t wordindx = slot >> 5;
        uint32_t mask = 1u << (slot & 31);

        sc->validFlags[wordindx] |= mask;

        if (sm->fssize[chunk] == 0) {
            sm->isusable[chunk] = 0;
            sm->ufscsize--;
        }

        if (outEntityIDs) {
            outEntityIDs[i] = (EntityID) {
                .slot = (chunk << CHUNKSHIFT) | slot,
                .generation = sc->generations[slot]
            };
        }

        markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
    }

    sm->dsize += count;
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_DESTROY_ENTITY_BULK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_destroyEntityBulk(ANYCORE* anycore, EntityID* entityIDs, uint32_t count) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (entityIDs == NULL) { return ANYCORE_ERR_NULL_POINTER; }
    if (count == 0) { return ANYCORE_SUCCESS; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_TransformManager* restrict ttm = &anycore->transformManager;

    ANYCORE_DirtyChunk* restrict adc = ttm->dirtyChunks;
    ANYCORE_SceneChunk* restrict asc = sm->sceneChunks;

    uint32_t skippedcount = 0;
    for (uint32_t i = 0; i < count; i++) {
        const EntityID entityID = entityIDs[i];

        const uint32_t chunk    = entityID.slot >> CHUNKSHIFT;
        const uint32_t slot     = entityID.slot &  CHUNKMASK;
        const uint32_t mask     = 1u << (slot & 31);
        const uint32_t wordindx = slot >> 5;

        if (chunk >= sm->chunkcount) { skippedcount++; goto skip; }
        ANYCORE_SceneChunk* restrict sc = &asc[chunk];

        if (!((sc->validFlags[wordindx] & mask) &&
            (sc->generations[slot] == entityID.generation))) { skippedcount++; goto skip; }

        if (sc->lockFlags[wordindx] & mask) { skippedcount++; goto skip; }

        sc->validFlags[wordindx] &= ~mask;
        sc->lockFlags[wordindx]  &= ~mask;
        sc->freeSlots[sm->fssize[chunk]++] = slot;

        if (sm->isusable[chunk] != 1) {
            sm->usablefsc[sm->ufscsize++] = chunk;
            sm->isusable[chunk] = 1;
        }

        ANYCORE_DirtyChunk* restrict dc = &adc[chunk];

        markDirty(ttm, dc, ttm->dcsflags, chunk, slot, wordindx, mask);
        markCreateFlag(dc, wordindx, mask, 0);
        skip:
    }
    sm->dsize -= (count - skippedcount);

    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_LOCK_ENTITY_BULK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_lockEntityBulk(ANYCORE* anycore, EntityID* entityIDs, uint32_t count) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (entityIDs == NULL) { return ANYCORE_ERR_NULL_POINTER; }
    if (count == 0) { return ANYCORE_SUCCESS; }
    
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    for (uint32_t i = 0; i < count; i++) {
        const EntityID eid = entityIDs[i];
        uint32_t chunk    = eid.slot >> CHUNKSHIFT;
        uint32_t slot     = eid.slot &  CHUNKMASK;
        
        if (chunk >= sm->chunkcount) { goto skip; }
        
        ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];
        uint32_t wordindx = slot >> 5;
        uint32_t mask     = 1u << (slot & 31);

        if (!((sc->validFlags[wordindx] & mask) && (sc->generations[slot] == eid.generation))) { goto skip; }
        sc->lockFlags[wordindx] |= mask;

        skip:        
    }
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_UNLOCK_ENTITY_BULK
ANYCORE_EXPORT ANYCORE_RESULT ANYCORE_unlockEntityBulk(ANYCORE* anycore, EntityID* entityIDs, uint32_t count) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }
    if (entityIDs == NULL) { return ANYCORE_ERR_NULL_POINTER; }
    if (count == 0) { return ANYCORE_SUCCESS; }
    
    ANYCORE_SceneManager* sm = &anycore->sceneManager;

    for (uint32_t i = 0; i < count; i++) {
        const EntityID eid = entityIDs[i];
        uint32_t chunk    = eid.slot >> CHUNKSHIFT;
        uint32_t slot     = eid.slot &  CHUNKMASK;
        
        if (chunk >= sm->chunkcount) { goto skip; }
        
        ANYCORE_SceneChunk* sc = &sm->sceneChunks[chunk];
        uint32_t wordindx = slot >> 5;
        uint32_t mask     = 1u << (slot & 31);

        if (!((sc->validFlags[wordindx] & mask) && (sc->generations[slot] == eid.generation))) { goto skip; }
        sc->lockFlags[wordindx] &= ~mask;
        
        skip:        
    }
    return ANYCORE_SUCCESS;
}
#endif

#if ANYCORE_ENABLE_DESTROY_ALL_ENTITIES
ANYCORE_EXPORT uint32_t ANYCORE_destroyAllEntities(ANYCORE* anycore) {
    if (anycore == NULL) { return ANYCORE_ERR_INVALID_ANYCORE; }

    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    ANYCORE_TransformManager* restrict ttm = &anycore->transformManager;
    ANYCORE_DirtyChunk* restrict adc = ttm->dirtyChunks;

    uint32_t totaldestroyed = 0;
    for (uint32_t c = 0; c < sm->chunkcount; c++) {
        ANYCORE_SceneChunk* restrict sc = &sm->sceneChunks[c];
        ANYCORE_DirtyChunk* restrict dc = &adc[c];

        uint32_t words = (CHUNKMASK >> 5) + 1;
        uint32_t chunk_modified = 0;

        for (uint32_t w = 0; w < words; w++) {
            uint32_t todelete = sc->validFlags[w] & ~sc->lockFlags[w];
            if (todelete == 0) { continue; }

            for (uint32_t bit = 0; bit < 32; bit++) {
                uint32_t mask = 1u << bit;
                if (todelete & mask) {
                    uint32_t slot = (w << 5) + bit;

                    sc->validFlags[w] &= ~mask;
                    sc->freeSlots[sm->fssize[c]++] = slot;

                    markDirty(ttm, dc, ttm->dcsflags, c, slot, w, mask);
                    markCreateFlag(dc, w, mask, 0);

                    totaldestroyed++;
                    chunk_modified = 1;
                }
            }
        }

        if (chunk_modified && sm->isusable[c] != 1) {
            sm->usablefsc[sm->ufscsize++] = c;
            sm->isusable[c] = 1;
        }
    }

    sm->dsize -= totaldestroyed;
    return totaldestroyed;
}
#endif

#if ANYCORE_ENABLE_LOCK_ALL_ENTITIES
ANYCORE_EXPORT uint32_t ANYCORE_lockAllEntities(ANYCORE* anycore) {
    if (anycore == NULL) { return 0; }
    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    uint32_t totallocked = 0;

    for (uint32_t c = 0; c < sm->chunkcount; c++) {
        ANYCORE_SceneChunk* restrict sc = &sm->sceneChunks[c];
        uint32_t words = (CHUNKMASK >> 5) + 1;

        for (uint32_t w = 0; w < words; w++) {
            uint32_t tolock = sc->validFlags[w] & ~sc->lockFlags[w];
            if (tolock == 0) { goto skip; }

            sc->lockFlags[w] |= tolock;
            totallocked += __builtin_popcount(tolock);

            skip:
        }
    }
    return totallocked;
}
#endif

#if ANYCORE_ENABLE_UNLOCK_ALL_ENTITIES
ANYCORE_EXPORT uint32_t ANYCORE_unlockAllEntities(ANYCORE* anycore) {
    if (anycore == NULL) { return 0; }
    ANYCORE_SceneManager* restrict sm = &anycore->sceneManager;
    uint32_t totalunlocked = 0;

    for (uint32_t c = 0; c < sm->chunkcount; c++) {
        ANYCORE_SceneChunk* restrict sc = &sm->sceneChunks[c];
        uint32_t words = (CHUNKMASK >> 5) + 1;

        for (uint32_t w = 0; w < words; w++) {
            uint32_t tounlock = sc->lockFlags[w];
            if (tounlock == 0) { goto skip; }

            sc->lockFlags[w] &= ~tounlock;
            totalunlocked += __builtin_popcount(tounlock);

            skip:
        }
    }
    return totalunlocked;
}
#endif

#if ANYCORE_ENABLE_GET_ACTIVE_CHUNK_COUNT
ANYCORE_EXPORT uint32_t ANYCORE_getActiveChunkCount(ANYCORE* anycore, uint32_t index) {
    if (anycore == NULL || index >= anycore->sceneManager.chunkcount) { return 0; }
    return CHUNKSIZE - anycore->sceneManager.fssize[index];
}
#endif

#if ANYCORE_ENABLE_GET_LAST_CHUNK_VALID_ENTITY_COUNT
ANYCORE_EXPORT uint32_t ANYCORE_getLastChunkValidEntityCount(ANYCORE* anycore) {
    if (anycore == NULL) { return 0; }
    ANYCORE_SceneManager* sm = &anycore->sceneManager;
    return CHUNKSIZE - sm->fssize[sm->chunkcount - 1];
}
#endif
