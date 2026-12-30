// Reading the item data of what an actor or container carries, as the records
// of placed ones hold it. Working names. Cell::LoadReference has its own reader
// for local counts, as its warning differs.
#ifndef GAME_SAVED_ITEM_DATA_H
#define GAME_SAVED_ITEM_DATA_H

#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/debug.h>
#include <game/item_data.h>
#include <game/tes3_file.h>

// The SLCS subrecord, and its older form. Working names.
struct LocalCounts {
    unsigned int m_uiShorts;
    unsigned int m_uiLongs;
    unsigned int m_uiFloats;
};

struct LocalCountsOld {
    unsigned int m_uiShorts;
    unsigned int m_uiLongs;
    unsigned int m_uiFloats;
    unsigned int m_uiUnused;
};

static inline bool ReadLocalCounts(TES3File* pFile, LocalCounts& kCounts, PhysicalObject* pHolder) {
    if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(LocalCounts)) {
        pFile->ReadChunkData(&kCounts, 0);
        return true;
    }
    if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(LocalCountsOld)) {
        LocalCountsOld kOld;
        pFile->ReadChunkData(&kOld, 0);
        kCounts.m_uiShorts = kOld.m_uiShorts;
        kCounts.m_uiLongs = kOld.m_uiLongs;
        kCounts.m_uiFloats = kOld.m_uiFloats;
        return true;
    }
    ReportWarning("Invalid local count data found for container item of '%s'.", pHolder->PhysicalObject::GetObjectID());
    return false;
}

// For the loaders, which name their locals alike: pFile, pcBuffer, pStack (the
// last item read) and pItemData (its item data the last XIDX chose). The other
// item subrecords fill that in.
#define HAS_ITEM_DATA (pStack && pStack->m_pVariables && pItemData)

// The owner is kept by name until ResolveInternalIDs; a letter after the name
// tells an NPC from a faction.
#define READ_OWNER(cKind) { \
            if (!HAS_ITEM_DATA) break; \
            pFile->ReadChunkData(pcBuffer, 0); \
            pItemData->m_pOwner = malloc(strlen(pcBuffer) + 2); \
            strcpy((char*)pItemData->m_pOwner, pcBuffer); \
            ((char*)pItemData->m_pOwner)[strlen(pcBuffer)] = cKind; \
            ((char*)pItemData->m_pOwner)[strlen(pcBuffer) + 1] = 0; \
            break; \
        }

#endif // GAME_SAVED_ITEM_DATA_H
