// TES3::NonDynamicData: unloading every record, before other files are loaded.
#include <string.h>
#include <game/active_file.h>
#include <game/cell.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/game_setting.h>
#include <game/iterated_list.h>
#include <game/land_texture.h>
#include <game/mesh_data.h>
#include <game/ni_pick.h>
#include <game/static.h>
#include <game/stl_list.h>
#include <ni/NiNode.h>

// Only its reference count matters here; it has no header of its own yet.
class NiSourceTexture : public NiRefObject {};

extern NiPick g_kFloorPick;        // 0x007cfbf0

void ForgetLandQueryCell();        // 0x0048e400: clears g_pLandQueryCell; working name

// iSex 0 is the male base animation, 1 the female one; iFirstPerson 1 picks
// the ".1st" file.
inline const char* NonDynamicData::GetBaseAnimationFile(int iSex, int iFirstPerson) {
    switch (iSex) {
    case 0:
        return iFirstPerson == 1 ? "base_anim.1st.nif" : "base_anim.nif";
    case 1:
        if (iFirstPerson == 1) return "base_anim_female.1st.nif";
        return "base_anim_female.nif";
    }
    return 0;
}

// Takes every record off a list and deletes it.
static inline void DeleteRecords(IteratedList*& rpList) {
    while (rpList->m_uiCount) {
        BaseObject* pRecord = (BaseObject*)rpList->GetFirst()->m_pData;
        rpList->RemoveData(pRecord);
        delete pRecord;
    }
}

// Lets go of what the last pick was cast at and what it hit.
static inline void ForgetPick(NiPick& kPick) {
    kPick.m_spRoot = 0;
    kPick.ClearResults();
}

// The groups and keyframes of one of the four base animations.
static inline void ReleaseBaseAnimation(NonDynamicData* pData, int iSex, int iFirstPerson) {
    if (pData->m_apBaseAnimations[iSex * 2 + iFirstPerson]) {
        DebugTrace("Clearing Anim Sequence for baseanim '%s'.", pData->GetBaseAnimationFile(iSex, iFirstPerson));
        pData->m_pMeshData->ReleaseKeyframes(pData->m_apBaseAnimations[iSex * 2 + iFirstPerson]);
        pData->m_apBaseAnimations[iSex * 2 + iFirstPerson] = 0;
        memset(pData->m_apBaseAnimationGroups[iSex * 2 + iFirstPerson], 0, sizeof(pData->m_apBaseAnimationGroups[0]));
    }
}

// The skeleton of one of the four base animations.
static inline void ReleaseBaseSkeleton(NonDynamicData* pData, int iSex, int iFirstPerson) {
    if (pData->m_aspBaseSkeletons[iSex * 2 + iFirstPerson]) {
        DebugTrace("Clearing 3D for baseanim '%s'.", pData->GetBaseAnimationFile(iSex, iFirstPerson));
        pData->m_pMeshData->ReleaseMesh(pData->m_aspBaseSkeletons[iSex * 2 + iFirstPerson]);
        pData->m_aspBaseSkeletons[iSex * 2 + iFirstPerson] = 0;
    }
}

int DataLoader::Clear() {
    m_bUnknownB379 = true;
    m_pPlayerSaveGame = 0;
    m_spMapTexture = 0;
    ForgetPick(g_kFloorPick);
    ForgetPick(g_kMobPick);
    g_pDataHandler->UnloadCells(false);
    int i;
    for (i = 0; i < SKILL_COUNT; i++) {
        m_akSkills[i].Clear();
        m_akSkills[i].m_iSkill = i;
    }
    for (i = 0; i < 143; i++) {
        m_akMagicEffects[i].ClearData();
        m_akMagicEffects[i].m_iID = i;
    }
    delete (GameSettingTable*)m_ppGameSettings;
    m_ppGameSettings = (GameSetting**)new GameSettingTable;
    for (int iSex = 0; iSex < 2; iSex++) {
        for (int iFirstPerson = 0; iFirstPerson < 2; iFirstPerson++) {
            ReleaseBaseAnimation(this, iSex, iFirstPerson);
            ReleaseBaseSkeleton(this, iSex, iFirstPerson);
        }
    }
    for (i = 0; i < 3; i++) {
        if (m_apBaseBeastAnimations[i]) ClearBaseAnimation(m_apBaseBeastAnimations[i]);
        if (m_aspBaseBeastSkeletons[i]) ClearBaseSkeleton(m_aspBaseBeastSkeletons[i]);
    }
    memset(m_apBaseAnimationGroups, 0, sizeof(m_apBaseAnimationGroups));
    memset(m_apBaseBeastAnimationGroups, 0, sizeof(m_apBaseBeastAnimationGroups));
    DeleteRecords(m_pRaces);
    DeleteRecords(m_pRegions);
    DeleteRecords(m_pBirthsigns);
    DeleteRecords(m_pStartScripts);
    DeleteRecords(m_pClasses);
    DeleteRecords(m_pScripts);
    DeleteRecords(m_pFactions);
    DeleteRecords(m_pSounds);
    DeleteRecords(m_pSoundGenerators);
    DeleteRecords(m_pGlobals);
    while (m_pDialogues->m_uiCount) {
        Dialogue* pDialogue = (Dialogue*)m_pDialogues->GetFirst()->m_pData;
        m_pAllDialoguesById->Remove(pDialogue->GetTopicName());
        m_pDialogues->RemoveData(pDialogue);
        delete pDialogue;
    }
    ClearDialogueEntries();
    while (m_pLandTextures->m_uiCount) {
        LandTexture* pTexture = (LandTexture*)m_pLandTextures->GetFirst()->m_pData;
        m_pLandTextures->RemoveData(pTexture);
        pTexture->UnloadTexture();
        delete pTexture;
    }
    m_pLights->RemoveAll();
    ForgetLandQueryCell();
    for (StlList::Node* p = m_pCells->GetHead(); p; p = m_pCells->GetNextNode(p)) delete (Cell*)p->m_pData;
    m_pCells->RemoveAll();
    m_pSpells->Clear();
    m_pAllObjectsById->Clear();
    m_pAllDialoguesById->Clear();
    m_pObjects->Clear();
    for (unsigned int uiMod = 0; uiMod < m_uiActiveModCount; uiMod++) m_apActiveMods[uiMod] = 0;
    m_uiActiveModCount = 0;
    if (!m_bIsSavingOrLoading && m_pSaveGameDuringLoadSave) {
        if (!m_cUnknownB374) ((ActiveFile*)m_pSaveGameDuringLoadSave)->SetActive(false);
        delete m_pSaveGameDuringLoadSave;
        m_pSaveGameDuringLoadSave = 0;
    }
    g_pDoorMarker = 0;
    g_pTravelMarker = 0;
    g_pNorthMarker = 0;
    g_pPrisonMarker = 0;
    g_pTempleMarker = 0;
    g_pDivineMarker = 0;
    m_bUnknownB379 = false;
    return 1;
}
