// TES3::NonDynamicData: writing the records of a save game or a master file.
#include <string.h>
#include <game/active_file.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/iterated_list.h>
#include <game/kill_counter.h>
#include <game/loading_bar.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/projectile_manager.h>
#include <game/program_flow.h>
#include <game/quest.h>
#include <game/reference.h>
#include <game/save_game_data.h>
#include <game/stl_list.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <game/world_map_image.h>

const int GMST_sNotifyMessage4 = 0x1FE;

void UI_DestroyLoadingMenu();                     // 0x005deea0
// Writes a reference in a cell's record. Working name.
void SaveReference(int iUnknown1, Reference* pReference, TES3File* pFile, int iUnknown2, int iUnknown3, int iUnknown4);   // 0x004e1400

// Always 0: the plugins that went into a new master file are deleted.
static int s_iKeepMergedFiles;             // 0x007a6004: working name

// Have a method that the class's header does not have yet.
class SavedPlayer : public MobilePlayer {
public:
    void SavePlayerData(TES3File* pFile);  // 0x00566770: the PCDT record; working name
};
class SavedJournal : public JournalHTML {
public:
    void Save(TES3File* pFile);            // 0x00414fa0: the JOUR record; working name
};

inline void NonDynamicData::CloseGameFiles() {
    for (StlList::Node* p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
        TES3File* pFile = (TES3File*)p->m_pData;
        if (pFile) pFile->Close();
    }
}

static inline int GetCount(IteratedList* pList) {
    return pList->m_uiCount;
}

static inline int GetGlobalCount(NonDynamicData* pData) {
    return GetCount(pData->m_pGlobals);
}

// Counts records as written, and returns the percentage that is done.
static inline int CountRecords(int iCount) {
    g_pDataHandler->IncrementLoadedRecords(iCount);
    return (int)(g_pDataHandler->GetTotalLoadedRecordsFraction() * 100.0f);
}

// Whether a record goes in the file: all do in a master file, and in a save
// game those that changed or are in no other file.
static inline bool IsToBeSaved(Object* pObject, TES3File* pFile, bool bToMaster) {
    return bToMaster || pObject->GetModified() || pObject->GetSourceMod() == pFile || !pObject->GetSourceMod();
}

int NonDynamicData::WriteRecords(int iUnused, bool bToMaster) {
    if (m_bIsModifyingMasters) {
        ReportWarning("Save restarted before previous Save was finished.");
        return 0;
    }
    m_bIsModifyingMasters = true;
    LogProgramFlow("Begin Saving...");
    LogProgramFlow("...Prepare files");
    TES3File* pFile = 0;
    int iPercent;
    if (m_pSaveGameDuringLoadSave) pFile = m_pSaveGameDuringLoadSave;
    LogProgramFlow("...Create TES and Fill and Save header");
    if (!((ActiveFile*)pFile)->Create(true)) {
        ReportWarning("CreateTES failed for file '%s'. Save aborted.", pFile->m_szFileName);
        CloseGameFiles();
        m_bIsModifyingMasters = false;
        return 0;
    }
    if (bToMaster) ((ActiveFile*)pFile)->SetFlag01(true);
    pFile->ClearMasters();
    unsigned int i;
    for (i = 0; i < m_uiActiveModCount; i++) {
        TES3File* pMaster = m_apActiveMods[i];
        if (pMaster != pFile && (pMaster->GetFlag01() || pFile->GetFlag20()) && _stricmp(pFile->m_szFileName, pMaster->m_szFileName)
            && (!g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading || !pMaster->GetFlag40())) {
            pFile->AddMaster(pMaster->m_szFileName);
        }
    }
    pFile->CollectActiveMods2(m_pGameFiles, true);
    ((ActiveFile*)pFile)->WriteHeader();
    pFile->m_uiCountRecords = 0;

    g_pWorldController->SuspendFaders(true);

    // The objects count twice: their records, and the marks of stolen items.
    int iTotal = GetGlobalCount(this) + GetCount(m_pClasses) + GetCount(m_pFactions) + GetCount(m_pScripts) + GetCount(m_pRegions) + m_pObjects->GetCount();
    iTotal += m_pSpells->GetCount();
    iTotal += m_pCells->GetCount();
    iTotal += GetCount(m_pDialogues) + m_pObjects->GetCount() + 100;
    g_pDataHandler->SetTotalRecords(0, false);
    g_pDataHandler->SetTotalRecords(iTotal, false);
    g_pGame->RenderNextFrame(1);
    g_pGame->RenderNextFrame(1);
    UI_ShowLoadingMenu((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage4), iTotal);

    LogProgramFlow("...SAVE globals and classes");
    IteratedList::Node* pNode;
    for (pNode = m_pGlobals->GetFirst(); pNode; pNode = m_pGlobals->GetNext()) {
        BaseObject* pGlobal = (BaseObject*)pNode->m_pData;
        TES3File* pSourceMod = pGlobal->GetSourceMod();
        pGlobal->SetObjectModified(true);
        SaveObjectRecord(pGlobal, bToMaster);
        pGlobal->SetSourceMod(pSourceMod);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }
    for (pNode = m_pClasses->GetFirst(); pNode; pNode = m_pClasses->GetNext()) {
        SaveObjectRecord((BaseObject*)pNode->m_pData, bToMaster);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }
    LogProgramFlow("...SAVE factions");
    for (pNode = m_pFactions->GetFirst(); pNode; pNode = m_pFactions->GetNext()) {
        SaveObjectRecord((BaseObject*)pNode->m_pData, bToMaster);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }
    LogProgramFlow("...SAVE scripts and regions");
    for (pNode = m_pScripts->GetFirst(); pNode; pNode = m_pScripts->GetNext()) {
        SaveObjectRecord((BaseObject*)pNode->m_pData, bToMaster);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }
    for (pNode = m_pRegions->GetFirst(); pNode; pNode = m_pRegions->GetNext()) {
        SaveObjectRecord((BaseObject*)pNode->m_pData, bToMaster);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }

    LogProgramFlow("...SAVE the spells");
    Object* pObject;
    if (bToMaster) {
        for (pObject = (Object*)m_pObjects->GetHead(); pObject; pObject = (Object*)m_pObjects->GetNext((Reference*)pObject)) {
            if (IsSourcelessObject(pObject)) {
                if (!pObject->GetSourceMod()) pObject->SetSourceMod(pFile);
                SaveObjectRecord(pObject, bToMaster);
            }
        }
    }
    pObject = (Object*)m_pSpells->GetHead();
    while (pObject) {
        if (!pObject->GetSourceMod()) pObject->SetSourceMod(pFile);
        if (IsToBeSaved(pObject, pFile, bToMaster)) SaveObjectRecord(pObject, bToMaster);
        pObject = (Object*)m_pSpells->GetNext((Reference*)pObject);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }

    LogProgramFlow("...SAVE all objects");
    pObject = (Object*)m_pObjects->GetHead();
    while (pObject) {
        if (!IsSourcelessObject(pObject)) {
            if (!pObject->GetSourceMod()) pObject->SetSourceMod(pFile);
            if (IsToBeSaved(pObject, pFile, bToMaster)) SaveObjectRecord(pObject, bToMaster);
        }
        pObject = (Object*)m_pObjects->GetNext((Reference*)pObject);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }
    if (!bToMaster) pFile->m_i4EC = 0;

    LogProgramFlow("...SAVE all Cells and Refs");
    StlList::Node* pCellNode = m_pCells->GetHead();
    while (pCellNode) {
        Cell* pCell = (Cell*)pCellNode->m_pData;
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
        // An unchanged cell is not written.
        if (!((Object*)pCell)->GetModified() && !pCell->GetCellModified() && pCell->GetSourceMod()) {
            pCellNode = m_pCells->GetNextNode(pCellNode);
            continue;
        }
        pCell->SetObjectModified(true);
        SaveObjectRecord(pCell, bToMaster);
        pCellNode = m_pCells->GetNextNode(pCellNode);
    }
    if (m_pPlayerSaveGame) {
        m_pPlayerSaveGame->WriteFileHeader(m_pSaveGameDuringLoadSave);
        SaveReference(0, m_pPlayerSaveGame, m_pSaveGameDuringLoadSave, 0, 0, 1);
        m_pPlayerSaveGame->SetSourceMod(0);
        m_pSaveGameDuringLoadSave->EndRecord();
    }

    // The journal comes before the other topics.
    LogProgramFlow("...SAVE dialogue");
    if (m_cUnknownB374) SortDialoguesByNameLength();
    for (pNode = m_pDialogues->GetFirst(); pNode; pNode = m_pDialogues->GetNext()) {
        Dialogue* pDialogue = (Dialogue*)pNode->m_pData;
        if (pDialogue->m_ucType == DIALOGUE_JOURNAL) {
            SaveObjectRecord(pDialogue, bToMaster);
            iPercent = CountRecords(1);
            MoveLoadingBar(iPercent);
        }
    }
    for (pNode = m_pDialogues->GetFirst(); pNode; pNode = m_pDialogues->GetNext()) {
        Dialogue* pDialogue = (Dialogue*)pNode->m_pData;
        if (pDialogue->m_ucType != DIALOGUE_JOURNAL) {
            SaveObjectRecord(pDialogue, bToMaster);
            iPercent = CountRecords(1);
            MoveLoadingBar(iPercent);
        }
    }

    IteratedList* pQuests = &g_pWorldController->m_pJournalController->m_kQuests;
    for (pNode = pQuests->GetFirst(); pNode; pNode = pQuests->GetNext()) {
        ((Quest*)pNode->m_pData)->SaveRecordSpecific(m_pSaveGameDuringLoadSave);
    }
    ((SavedJournal*)g_pWorldController->m_pJournalHTML)->Save(m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(10);
    MoveLoadingBar(iPercent);
    g_pWorldController->m_pPlayerKills->Save(m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(10);
    MoveLoadingBar(iPercent);
    WriteMapImage(this, m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(40);
    MoveLoadingBar(iPercent);
    g_pWorldController->m_pMobManager->m_pProjectileManager->SaveProjectiles(m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(10);
    MoveLoadingBar(iPercent);
    ((SavedPlayer*)g_pWorldController->GetMobilePlayer())->SavePlayerData(m_pSaveGameDuringLoadSave);
    pObject = (Object*)m_pObjects->GetHead();
    while (pObject) {
        pObject->SaveStolenFlags(m_pSaveGameDuringLoadSave);
        pObject = (Object*)m_pObjects->GetNext((Reference*)pObject);
        iPercent = CountRecords(1);
        MoveLoadingBar(iPercent);
    }

    m_pSaveGameDuringLoadSave->WriteRecordHeader(0x454D4147 /* GAME */);
    SaveGameData kData;
    Cell* pCurrentCell = g_pDataHandler->GetCurrentCell();
    strcpy(kData.m_szCellName, pCurrentCell->GetObjectID());
    kData.m_iGridX = pCurrentCell->GetExteriorGridX();
    kData.m_iGridY = pCurrentCell->GetExteriorGridY();
    kData.m_iCurrentWeather = g_pWorldController->m_pWeatherController->GetCurrentWeatherIndex();
    kData.m_iNextWeather = g_pWorldController->m_pWeatherController->GetNextWeatherIndex();
    kData.m_cTransition = (signed char)(g_pWorldController->m_pWeatherController->m_fTransitionScalar * 100.0f);
    float fHoursRemaining = g_pWorldController->m_pWeatherController->m_fHoursRemaining;
    kData.m_fHoursRemaining = fHoursRemaining;
    kData.m_iDaysRemaining = g_pWorldController->m_pWeatherController->m_iDaysRemaining;
    kData.m_bSecundaRed = g_pWorldController->m_pWeatherController->GetMoonSecunda()->m_bRed;
    m_pSaveGameDuringLoadSave->WriteChunkData(0x54444D47 /* GMDT */, &kData, sizeof(kData));
    m_pSaveGameDuringLoadSave->EndRecord();

    g_pWorldController->m_pMagicInstanceController->Save(m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(20);
    MoveLoadingBar(iPercent);
    g_pWorldController->m_pVFXManager->Save(m_pSaveGameDuringLoadSave);
    iPercent = CountRecords(10);
    MoveLoadingBar(iPercent);

    // A new master file replaces the plugins that went into it.
    LogProgramFlow("...Close TES and any masters");
    pFile->WriteRecordCount();
    bool bSaved = pFile->Close();
    if (bToMaster) {
        s_iKeepMergedFiles = 0;
        for (i = 0; i < m_uiActiveModCount; i++) {
            TES3File* pMerged = m_apActiveMods[i];
            if (!pMerged->GetFlag01()) {
                pMerged->Close();
                if (!s_iKeepMergedFiles) pMerged->Delete();
            }
        }
    }
    CloseGameFiles();
    LogProgramFlow("SAVE COMPLETE.");
    MoveLoadingBar(100.0f);
    UI_DestroyLoadingMenu();
    g_pWorldController->SuspendFaders(false);
    m_bIsModifyingMasters = false;
    return bSaved;
}
