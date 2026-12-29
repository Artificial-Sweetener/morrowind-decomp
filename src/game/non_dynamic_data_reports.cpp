// TES3::NonDynamicData: the console reports that count objects and references.
#include <stdio.h>
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/object.h>
#include <game/object_type_index.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/util.h>
#include <game/world_controller.h>

// Spells out a record tag: 'ITCA' becomes "ACTI".
static inline void GetTagText(int iTag, char* pcText) {
    pcText[0] = iTag & 0xFF;
    pcText[1] = (iTag & 0xFF00) >> 8;
    pcText[2] = (iTag & 0xFF0000) >> 16;
    pcText[3] = (iTag & 0xFF000000) >> 24;
    pcText[4] = 0;
}

void NonDynamicData::OutputObjCounts() {
    Object* pObject = m_pObjects->GetHead();
    int iTotal = 0;
    int iNPCClones = 0;
    int iCreatureClones = 0;
    int iContainerClones = 0;
    char* pcText = g_kThreadSafeStringBuffer.Get();
    char* pcTag = g_kThreadSafeStringBuffer.GetSecondary();
    int aiCounts[OBJECT_TYPE_COUNT];
    memset(aiCounts, 0, sizeof(aiCounts));
    for (; pObject; pObject = m_pObjects->GetNext((Reference*)pObject)) {
        int iIndex = GetObjectTypeIndex(pObject->m_kObjectType.Get());
        if (iIndex >= 0) aiCounts[iIndex]++;
        switch (pObject->m_kObjectType.Get()) {
        case '_CPN':
            if (pObject->IsActorInstance()) iNPCClones++;
            break;
        case 'TNOC':
            if (pObject->IsActorInstance()) iContainerClones++;
            break;
        case 'AERC':
            if (pObject->IsActorInstance()) iCreatureClones++;
            break;
        }
        iTotal++;
    }
    aiCounts[GetObjectTypeIndex('LEPS')] = m_pSpells->GetCount();
    char* pcUnused = g_kThreadSafeStringBuffer.GetTertiary();
    sprintf(pcUnused, g_szEmptyString);
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++) {
        GetTagText(g_aiObjectTypeTags[i], pcTag);
        sprintf(pcText, "%s:\t\t%i\n", pcTag, aiCounts[i]);
        ConsolePrintf(g_pWorldController, pcText);
        switch (i) {
        case OBJECT_TYPE_CREATURE:
            sprintf(pcText, "...Clones:\t%i\n", iCreatureClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        case OBJECT_TYPE_NPC:
            sprintf(pcText, "...Clones:\t%i\n", iNPCClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        case OBJECT_TYPE_CONTAINER:
            sprintf(pcText, "...Clones:\t%i\n", iContainerClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        }
    }
    ConsolePrintf(g_pWorldController, g_szEmptyString);
    sprintf(pcText, "\nTOTAL...\t\t%i\n", iTotal);
    ConsolePrintf(g_pWorldController, pcText);
}

void NonDynamicData::OutputRefCounts() {
    int iWithExtra = 0;
    int iWithTeleports = 0;
    int iWithLocks = 0;
    int iTotal = 0;
    char* pcText = g_kThreadSafeStringBuffer.Get();
    char* pcTag = g_kThreadSafeStringBuffer.GetSecondary();
    char* pcUnused = g_kThreadSafeStringBuffer.GetTertiary();
    int aiCounts[OBJECT_TYPE_COUNT];
    memset(aiCounts, 0, sizeof(aiCounts));
    int iNPCClones = 0;
    int iCreatureClones = 0;
    int iContainerClones = 0;
    int iWithMobiles = 0;
    int iFromLeveled = 0;
    int iWith3D = 0;
    int iTemporary = 0;
    int iPersistent = 0;
    for (StlList::Node* pNode = m_pCells->GetHead(); pNode; pNode = m_pCells->GetNextNode(pNode)) {
        Cell* pCell = (Cell*)pNode->m_pData;
        ReferenceList* pList = &pCell->m_kPersistentRefs;
        Reference* pReference;
        if (pList) {
            for (pReference = pList->GetHead(); pReference; pReference = pList->GetNext(pReference)) {
                int iIndex = GetObjectTypeIndex(pReference->m_pBaseObject->m_kObjectType.Get());
                if (iIndex >= 0) aiCounts[iIndex]++;
                if (pReference->GetAttachedItemData()) iWithExtra++;
                if (pReference->GetAttachedLockData()) iWithLocks++;
                if (pReference->GetAttachedTravelDestination()) iWithTeleports++;
                if (pReference->m_pBaseObject->m_kObjectType.Get() == 'TNOC' && pReference->m_pBaseObject->IsActorInstance()) iContainerClones++;
                if (pReference->m_spSceneNode) iWith3D++;
                if (pReference->m_pBaseObject->GetPersistent()) iPersistent++;
                iTotal++;
            }
        }
        pList = pCell->GetTemporaryRefs();
        if (pList) {
            for (pReference = pList->GetHead(); pReference; pReference = pList->GetNext(pReference)) {
                int iIndex = GetObjectTypeIndex(pReference->m_pBaseObject->m_kObjectType.Get());
                if (iIndex >= 0) aiCounts[iIndex]++;
                if (pReference->GetAttachedItemData()) iWithExtra++;
                if (pReference->GetAttachedLockData()) iWithLocks++;
                if (pReference->GetAttachedTravelDestination()) iWithTeleports++;
                if (pReference->m_pBaseObject->m_kObjectType.Get() == 'TNOC' && pReference->m_pBaseObject->IsActorInstance()) iContainerClones++;
                if (pReference->m_spSceneNode) iWith3D++;
                if (pReference->GetPersistent()) iPersistent++;
                iTotal++;
                iTemporary++;
            }
        }
        pList = &pCell->m_kActors;
        if (pList) {
            for (pReference = pList->GetHead(); pReference; pReference = pList->GetNext(pReference)) {
                int iIndex = GetObjectTypeIndex(pReference->m_pBaseObject->m_kObjectType.Get());
                if (iIndex >= 0) aiCounts[iIndex]++;
                switch (pReference->m_pBaseObject->m_kObjectType.Get()) {
                case '_CPN':
                    if (pReference->m_pBaseObject->IsActorInstance()) iNPCClones++;
                    break;
                case 'AERC':
                    if (pReference->m_pBaseObject->IsActorInstance()) iCreatureClones++;
                    break;
                }
                if (pReference->GetAttachedMobileObject()) iWithMobiles++;
                if (pReference->GetLeveledBaseReference()) iFromLeveled++;
                if (pReference->m_spSceneNode) iWith3D++;
                if (pReference->GetPersistent()) iPersistent++;
                iTotal++;
            }
        }
    }
    sprintf(pcUnused, g_szEmptyString);
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++) {
        GetTagText(g_aiObjectTypeTags[i], pcTag);
        sprintf(pcText, "%s::\t\t%i\n", pcTag, aiCounts[i]);
        ConsolePrintf(g_pWorldController, pcText);
        switch (i) {
        case OBJECT_TYPE_CREATURE:
            sprintf(pcText, "...Clones::\t\t%i\n", iCreatureClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        case OBJECT_TYPE_NPC:
            sprintf(pcText, "...Clones::\t\t%i\n", iNPCClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        case OBJECT_TYPE_CONTAINER:
            sprintf(pcText, "...Clones::\t\t%i\n", iContainerClones);
            ConsolePrintf(g_pWorldController, pcText);
            break;
        }
    }
    ConsolePrintf(g_pWorldController, g_szEmptyString);
    sprintf(pcText, "...with extra:\t\t%i\n", iWithExtra);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...with locks:\t\t%i\n", iWithLocks);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...with teleports:\t\t%i\n", iWithTeleports);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...with mobile objects:\t\t%i\n", iWithMobiles);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...from leveled creatures:\t\t%i\n", iFromLeveled);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...with 3D:\t\t%i\n", iWith3D);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...that are temprefs:\t\t%i\n", iTemporary);
    ConsolePrintf(g_pWorldController, pcText);
    sprintf(pcText, "...that are persistent:\t\t%i\n", iPersistent);
    ConsolePrintf(g_pWorldController, pcText);
    ConsolePrintf(g_pWorldController, g_szEmptyString);
    sprintf(pcText, "\nTOTAL...\t\t%i\n", iTotal);
    ConsolePrintf(g_pWorldController, pcText);
}
