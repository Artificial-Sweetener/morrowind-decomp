// TES3::NonDynamicData: which kind of record an ID belongs to.
#include <string.h>
#include <game/birthsign.h>
#include <game/cell.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/race.h>
#include <game/region.h>
#include <game/script.h>
#include <game/sound.h>

inline Race* NonDynamicData::FindRace(const char* pcID) {
    for (IteratedList::Node* p = m_pRaces->GetFirst(); p; p = m_pRaces->GetNext()) {
        Race* pRace = (Race*)p->m_pData;
        if (!_stricmp(pRace->m_szID, pcID)) return pRace;
    }
    return 0;
}

inline Class* NonDynamicData::FindClass(const char* pcID) {
    for (IteratedList::Node* p = m_pClasses->GetFirst(); p; p = m_pClasses->GetNext()) {
        Class* pClass = (Class*)p->m_pData;
        if (!_stricmp(pClass->m_szID, pcID)) return pClass;
    }
    return 0;
}

inline Birthsign* NonDynamicData::FindBirthsign(const char* pcID) {
    for (IteratedList::Node* p = m_pBirthsigns->GetFirst(); p; p = m_pBirthsigns->GetNext()) {
        Birthsign* pBirthsign = (Birthsign*)p->m_pData;
        if (!_stricmp(pBirthsign->GetObjectID(), pcID)) return pBirthsign;
    }
    return 0;
}

inline Script* NonDynamicData::FindScriptByName(const char* pcID) {
    for (IteratedList::Node* p = m_pScripts->GetFirst(); p; p = m_pScripts->GetNext()) {
        Script* pScript = (Script*)p->m_pData;
        if (!_stricmp(pScript->GetObjectID(), pcID)) return pScript;
    }
    return 0;
}

inline Cell* NonDynamicData::GetCellByName(const char* pcName) {
    for (StlList::Node* p = m_pCells->GetHead(); p; p = m_pCells->GetNextNode(p)) {
        Cell* pCell = (Cell*)p->m_pData;
        if (!_stricmp(pCell->GetObjectID(), pcName)) return pCell;
    }
    return 0;
}

inline Faction* NonDynamicData::FindFaction(const char* pcID) {
    for (IteratedList::Node* p = m_pFactions->GetFirst(); p; p = m_pFactions->GetNext()) {
        Faction* pFaction = (Faction*)p->m_pData;
        if (!_stricmp(pFaction->m_acObjectID, pcID)) return pFaction;
    }
    return 0;
}

inline Sound* NonDynamicData::FindSound(const char* pcID) {
    m_kSoundsCriticalSection.Enter("GetSound");
    for (IteratedList::Node* p = m_pSounds->GetFirst(); p; p = m_pSounds->GetNext()) {
        Sound* pSound = (Sound*)p->m_pData;
        if (!_stricmp(pSound->m_szID, pcID)) {
            m_kSoundsCriticalSection.Leave();
            return pSound;
        }
    }
    m_kSoundsCriticalSection.Leave();
    return 0;
}

inline GlobalVariable* NonDynamicData::FindGlobalVariable(const char* pcID) {
    for (IteratedList::Node* p = m_pGlobals->GetFirst(); p; p = m_pGlobals->GetNext()) {
        GlobalVariable* pGlobal = (GlobalVariable*)p->m_pData;
        if (!_stricmp(pGlobal->GetObjectID(), pcID)) return pGlobal;
    }
    return 0;
}

inline Region* NonDynamicData::GetRegionById(const char* pcID) {
    for (IteratedList::Node* p = m_pRegions->GetFirst(); p; p = m_pRegions->GetNext()) {
        Region* pRegion = (Region*)p->m_pData;
        if (!_stricmp(pRegion->GetObjectID(), pcID)) return pRegion;
    }
    return 0;
}

int NonDynamicData::GetTypeOfID(const char* pcID) {
    BaseObject* pObject = m_pAllObjectsById->Find(pcID);
    if (pObject) return pObject->m_kObjectType.Get();
    if (FindRace(pcID)) return 'ECAR';
    if (FindClass(pcID)) return 'SALC';
    if (FindBirthsign(pcID)) return 'NGSB';
    if (FindScriptByName(pcID)) return 'TPCS';
    if (GetCellByName(pcID)) return 'LLEC';
    if (FindFaction(pcID)) return 'TCAF';
    if (FindSound(pcID)) return 'NUOS';
    if (FindGlobalVariable(pcID)) return 'BOLG';
    if (GetRegionById(pcID)) return 'NGER';
    return 0;
}
