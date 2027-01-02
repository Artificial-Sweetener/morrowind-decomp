// TES3::NonDynamicData: saving the game, and loading a save game.
#include <windows.h>
#include <string.h>
#include <game/active_file.h>
#include <game/actor_animation_controller.h>
#include <game/audio_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/fader.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/inventory_data.h>
#include <game/iterated_list.h>
#include <game/load_screen_manager.h>
#include <game/magic.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/ni_matrix.h>
#include <game/node_rotation.h>
#include <game/point_argument.h>
#include <game/program_flow.h>
#include <game/reference.h>
#include <game/save_file_name.h>
#include <game/script.h>
#include <game/shadow_manager.h>
#include <game/start_script.h>
#include <game/stl_list.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>

// TES3::cellChange takes its two points by value.
void CellChange(PointArgument kPosition, PointArgument kOrientation, Cell* pCell, int iUnknown);   // 0x0045cef0
void UI_CloseContentsMenu();                            // 0x005b46b0
void UI_LayoutMultiMenu(int iUnknown);                  // 0x005f43a0
bool UI_UpdateMenuMode();                               // 0x00594d80
void UpdateActiveMagicEffectIcons();                    // 0x005e2480
bool UI_SelectMagicSpell(Spell* pSpell);                // 0x005e4200
void UI_SelectMagicItem(BaseObject* pObject, ItemData* pItemData);   // 0x005e4300: working name

// The map menu's grid of cell images. Working name.
class MapController {
public:
    // Adds or removes rows and columns.
    void Resize(int iWidth, int iHeight);               // 0x0041eea0: working name
};

// Has a method of DataHandler that its header does not have yet.
class SoundRemover : public DataHandler {
public:
    // Stops the sounds of one reference, or all sounds. The name is from the
    // label of its lock.
    void RemoveSounds(Reference* pReference);           // 0x0048c720
};

// The same for Game.
class MovieGame : public Game {
public:
    void ClearMovie();                                  // 0x00419650
};

// A node's local rotation (+0x2C) as the object that Assign takes.
static inline NiMatrix3* GetLocalRotation(NiNode* pNode) {
    return (NiMatrix3*)&((NodeRotationView*)pNode)->m_pLocalRotation;
}

static inline void SetSpellReadied(MobileActor* pActor, bool bReadied) {
    if (bReadied) {
        pActor->m_uiActorFlags |= MOBILE_FLAG_SPELL_READIED;
    } else {
        pActor->m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
    }
}

static inline void SetEntry(NiMatrix3& kMatrix, int iRow, int iColumn, float fEntry) {
    kMatrix.m_pEntry[iRow][iColumn] = fEntry;
}

const int MAP_CELLS = 3;                                // the map menu shows 3 by 3 cells

bool NonDynamicData::SaveGame(const char* pcFileName, const char* pcName) {
    DebugTrace("Begin SaveGame...");
    char acFileName[_MAX_PATH];
    char acPath[_MAX_PATH];
    acFileName[0] = 0;
    acPath[0] = 0;
    m_bIsSavingOrLoading = true;
    CreateDirectoryA("Saves", 0);
    if (pcFileName && strlen(pcFileName)) {
        strcpy(acFileName, pcFileName);
        char* pcExtension = strrchr(acFileName, '.');
        if (!pcExtension || _stricmp(pcExtension, ".ess")) strcat(acFileName, ".ess");
    } else {
        CreateSaveFileName(pcName, acFileName);
    }
    if (GetCurrentDirectoryA(sizeof(acPath), acPath) && strlen(acPath)) strcat(acPath, "\\Saves\\");
    TES3File* pFile = new TES3File(acPath, acFileName, 0);
    bool bSaved = false;
    if (pFile) {
        if (pcName && strlen(pcName)) {
            strcpy(pFile->m_szDescription, pcName);
        } else {
            strcpy(pFile->m_szDescription, g_szEmptyString);
        }
        ((ActiveFile*)pFile)->SetFlag20(true);
        pFile->SetToLoad(true);
        ((ActiveFile*)pFile)->SetActive(true);
        m_pSaveGameDuringLoadSave = pFile;
        g_pDataHandler->WaitForBackgroundThread();
        bSaved = WriteRecords(0, false) != 0;
        DetachSaveGame();
        m_pSaveGameDuringLoadSave = 0;
        if (bSaved) {
            delete m_pLastLoadedOrSavedGame;
            m_pLastLoadedOrSavedGame = pFile;
        } else {
            delete pFile;
        }
    }
    m_bIsSavingOrLoading = false;
    g_pDataHandler->AllowBackgroundThread();
    DebugTrace("End SaveGame...");
    return bSaved;
}

// The splash screen while a save game loads.
static inline void ShowLoadingSplash() {
    if (!g_pGame->m_pLoadScreenManager->IsBusy()) {
        char* pcPath = g_kThreadSafeStringBuffer.Get();
        g_pGame->m_pLoadScreenManager->PickSplash(pcPath, SPLASH_KIND_FLAG_ANY);
        g_pGame->m_pLoadScreenManager->ShowSplash(pcPath, true, true);
    }
}

static inline Script* FindScript(IteratedList*& rpScripts, const char* pcID) {
    for (IteratedList::Node* pNode = rpScripts->GetFirst(); pNode; pNode = rpScripts->GetNext()) {
        Script* pScript = (Script*)pNode->m_pData;
        if (!_stricmp(pScript->GetObjectID(), pcID)) return pScript;
    }
    return 0;
}

static inline EquipmentStack* GetCurrentEnchantedItem(MobileActor* pActor) {
    return &pActor->m_kCurrentEnchantedItem;
}

static inline void SetValue(GlobalVariable* pGlobal, float fValue) {
    pGlobal->m_fValue = fValue;
}

// Selects the spell or enchanted item that the player had selected. That
// readies it, so the flag for it is put back afterwards.
static inline void SelectSavedMagic() {
    bool bSpellReadied = g_pWorldController->GetMobilePlayer()->GetFlagSpellReadied();
    if (g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_pGeneric) {
        switch (g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_ucSourceType) {
        case MAGIC_SOURCE_SPELL:
            UI_SelectMagicSpell(g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_pSpell);
            break;
        case MAGIC_SOURCE_ENCHANTMENT:
            if (g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem.m_pObject) {
                UI_SelectMagicItem(GetCurrentEnchantedItem(g_pWorldController->GetMobilePlayer())->m_pObject, GetCurrentEnchantedItem(g_pWorldController->GetMobilePlayer())->m_pItemData);
            }
            break;
        }
        SetSpellReadied(g_pWorldController->GetMobilePlayer(), bSpellReadied);
    }
}

// Runs the scripts that run in every game: a fix for characters in old save
// games, and the files' start scripts.
static inline void StartSavedScripts(NonDynamicData* pData) {
    Script* pFixScript = FindScript(pData->m_pScripts, "GlobalFixNPCs");
    if (pFixScript) g_pWorldController->AddGlobalScript(pFixScript, 0);
    IteratedList* pStartScripts = g_pDataHandler->m_pNonDynamicData->m_pStartScripts;
    for (IteratedList::Node* pNode = pStartScripts->GetFirst(); pNode; pNode = pStartScripts->GetNext()) {
        StartScript* pStartScript = (StartScript*)pNode->m_pData;
        if (!pStartScript->GetDeleted()) {
            Script* pScript = pStartScript->m_pScript;
            if (pScript && !pScript->GetDeleted()) g_pWorldController->AddGlobalScript(pScript, 0);
        }
    }
}

// Update the lights and other effects on the player's two models.
static inline void UpdatePlayerEffects(MobilePlayer* pPlayer) {
    pPlayer->m_pReference->GetSceneGraphNode()->UpdateEffects();
}

static inline void UpdateFirstPersonEffects(MobilePlayer* pPlayer) {
    pPlayer->m_pFirstPersonReference->GetSceneGraphNode()->UpdateEffects();
}

// Lays out the menus as they are after character generation.
static inline void LayoutMenus() {
    float fCharGenState = g_pWorldController->m_pGvarCharGenState->m_fValue;
    g_pWorldController->m_pGvarCharGenState->m_fValue = 0.0f;
    UI_LayoutMultiMenu(1);
    SetValue(g_pWorldController->m_pGvarCharGenState, fCharGenState);
}

// Updates the lights and other effects on the land, or on the interior.
static inline void UpdateCellEffects() {
    if (!g_pDataHandler->m_pCurrentInteriorCell) {
        g_pDataHandler->m_pWorldLandscapeRoot->UpdateEffects();
    } else {
        g_pDataHandler->m_pCurrentInteriorCell->GetOrCreateStaticObjectsRoot()->UpdateEffects();
    }
}

// Loads the records of the save game, which replaces the last one.
static inline void LoadRecordsOf(DataLoader* pData, TES3File* pFile) {
    pData->m_pSaveGameDuringLoadSave = pFile;
    ((ActiveFile*)pFile)->SetActive(true);
    pFile->SetToLoad(true);
    pData->LoadSaveGameRecords(true);
    pData->DrawUnsavedMapParts(pFile);
    for (StlList::Node* pNode = pData->m_pGameFiles->GetHead(); pNode; pNode = pData->m_pGameFiles->GetNextNode(pNode)) {
        TES3File* pGameFile = (TES3File*)pNode->m_pData;
        if (pGameFile) pGameFile->Close();
    }
    pData->DetachSaveGame();
    g_pDataHandler->SetTotalRecords(0, true);
    delete pData->m_pLastLoadedOrSavedGame;
    pData->m_pLastLoadedOrSavedGame = pFile;
    pData->m_pSaveGameDuringLoadSave = 0;
}

bool DataLoader::LoadGameInGame(const char* pcFileName) {
    DebugTrace("Begin LoadGame...");
    if (g_pWorldController->m_pHitFader) g_pWorldController->m_pHitFader->FinishFade();
    TES3File* pFile = OpenSaveGame(pcFileName);
    if (!pFile) {
        DebugTrace("End LoadGame...CreateLoadGameFailure...");
        return false;
    }
    g_pDataHandler->SetTotalRecords(0, true);
    ShowLoadingSplash();
    g_pDataHandler->CancelBackgroundLoad();
    m_bIsSavingOrLoading = true;
    LogProgramFlow("Loading...Unloading current state...");
    bool bShadows = g_pWorldController->m_pShadowManager->m_bUseRealtimeShadows;
    g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
    delete g_pWorldController->m_pShadowManager;
    g_pWorldController->m_pShadowManager = 0;
    UI_CloseContentsMenu();
    ResetAlteredStuff(true);
    g_pUIMainRoot->DestroyChildren();
    g_pUIHelpRoot->DestroyChildren();
    if (g_pWorldController->m_pInventoryData) g_pWorldController->m_pInventoryData->DeleteAllTiles();
    UI_ShowLoadingMenu("Loading...", 100.0f);
    LoadRecordsOf(this, pFile);

    LayoutMenus();

    // The saved orientation's x and y are the sine and cosine of the player's
    // looking up or down.
    NiNode* pPlayerNode = m_pPlayerSaveGame->GetSceneGraphNode();
    NiPoint3 kOrientation;
    kOrientation = m_pPlayerSaveGame->m_kOrientation;
    NiMatrix3 kLookRotation(g_kIdentityMatrix);
    m_pPlayerSaveGame->m_kOrientation = NiPoint3(0.0f, 0.0f, kOrientation.z);
    GetLocalRotation(pPlayerNode)->Assign(m_pPlayerSaveGame->GetRotationMatrix(false));
    SetEntry(kLookRotation, 1, 1, kOrientation.x);
    SetEntry(kLookRotation, 1, 2, kOrientation.y);
    SetEntry(kLookRotation, 2, 1, -kOrientation.y);
    SetEntry(kLookRotation, 2, 2, kOrientation.x);
    ((MapController*)g_pWorldController->m_pMapController)->Resize(MAP_CELLS, MAP_CELLS);
    g_pDataHandler->m_bUseCellTransitionFader = !g_pDataHandler->m_bUseCellTransitionFader;
    kOrientation = NiPoint3::ZERO;
    kOrientation.z = m_pPlayerSaveGame->m_kOrientation.z;
    CellChange(m_pPlayerSaveGame->GetPlacement()->m_kPosition, kOrientation, g_pWorldController->m_pStartingCell, 1);
    g_pWorldController->GetMobilePlayer()->GetAnimationController()->SetUnknown70(kLookRotation);
    g_pDataHandler->RedrawMap();
    g_pDataHandler->UnloadCells(true);
    g_pDataHandler->UpdateCollisionGroupsForActiveCells(true);
    g_pWorldController->m_pMobManager->m_pProcessManager->ResetCollisionGroup();
    UpdateCellEffects();
    UpdatePlayerEffects(g_pWorldController->GetMobilePlayer());
    UpdateFirstPersonEffects(g_pWorldController->GetMobilePlayer());
    g_pWorldController->m_pShadowManager = new ShadowManager;
    g_pWorldController->m_pShadowManager->Initialize(g_pWorldController->m_kShadowCamera.m_spRoot, g_pWorldController->m_kShadowCamera.m_kCameraData.GetCamera(), g_pWorldController->m_kWorldCamera.m_spRoot);
    g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(bShadows);
    g_pWorldController->m_pMenuController->m_bUnknown3A = true;
    ((MovieGame*)g_pGame)->ClearMovie();
    g_pWorldController->m_bFlagMenuMode = true;
    UI_RequestMenuModeOff((UI_ID)UI_PROPERTY_NULL);
    UI_UpdateMenuMode();
    UpdateActiveMagicEffectIcons();
    SelectSavedMagic();
    StartSavedScripts(this);
    m_bIsSavingOrLoading = false;
    DebugTrace("End LoadGame...");
    return true;
}

bool DataLoader::LoadGameMainMenu(const char* pcFileName) {
    if (g_pWorldController->m_pHitFader) g_pWorldController->m_pHitFader->FinishFade();
    TES3File* pFile = OpenSaveGame(pcFileName);
    if (!pFile) {
        DebugTrace("End LoadGame...CreateLoadGameFailure...");
        return false;
    }
    g_pDataHandler->SetTotalRecords(0, true);
    ShowLoadingSplash();
    g_pDataHandler->CancelBackgroundLoad();
    m_bIsSavingOrLoading = true;
    g_pWorldController->m_pAudioController->StopMusic();
    ((SoundRemover*)g_pDataHandler)->RemoveSounds(0);
    bool bShadows = g_pWorldController->m_pShadowManager->m_bUseRealtimeShadows;
    g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
    UI_ShowLoadingMenu("Loading...", 100.0f);
    LoadRecordsOf(this, pFile);

    LayoutMenus();

    // The saved orientation's x and y are the sine and cosine of the player's
    // looking up or down.
    NiNode* pPlayerNode = m_pPlayerSaveGame->GetSceneGraphNode();
    NiPoint3 kOrientation;
    kOrientation = m_pPlayerSaveGame->m_kOrientation;
    NiMatrix3 kLookRotation(g_kIdentityMatrix);
    m_pPlayerSaveGame->m_kOrientation = NiPoint3(0.0f, 0.0f, kOrientation.z);
    GetLocalRotation(pPlayerNode)->Assign(m_pPlayerSaveGame->GetRotationMatrix(false));
    SetEntry(kLookRotation, 1, 1, kOrientation.x);
    SetEntry(kLookRotation, 1, 2, kOrientation.y);
    SetEntry(kLookRotation, 2, 1, -kOrientation.y);
    SetEntry(kLookRotation, 2, 2, kOrientation.x);
    if (!g_pWorldController->m_pStartingCell->IsInterior()) {
        ((MapController*)g_pWorldController->m_pMapController)->Resize(MAP_CELLS, MAP_CELLS);
    }
    g_pDataHandler->m_bUseCellTransitionFader = !g_pDataHandler->m_bUseCellTransitionFader;
    kOrientation = NiPoint3::ZERO;
    kOrientation.z = m_pPlayerSaveGame->m_kOrientation.z;
    CellChange(m_pPlayerSaveGame->GetPlacement()->m_kPosition, kOrientation, g_pWorldController->m_pStartingCell, 1);
    g_pWorldController->GetMobilePlayer()->GetAnimationController()->SetUnknown70(kLookRotation);
    g_pDataHandler->UpdateCollisionGroupsForActiveCells(true);
    g_pWorldController->m_pMobManager->m_pProcessManager->ResetCollisionGroup();
    UpdateCellEffects();
    UpdatePlayerEffects(g_pWorldController->GetMobilePlayer());
    UpdateFirstPersonEffects(g_pWorldController->GetMobilePlayer());
    g_pWorldController->m_pShadowManager->Initialize(g_pWorldController->m_kShadowCamera.m_spRoot, g_pWorldController->m_kShadowCamera.m_kCameraData.GetCamera(), g_pWorldController->m_kWorldCamera.m_spRoot);
    g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(bShadows);
    g_pWorldController->m_pMenuController->m_bUnknown3A = true;
    ((MovieGame*)g_pGame)->ClearMovie();
    g_pWorldController->m_bFlagMenuMode = true;
    UI_RequestMenuModeOff((UI_ID)UI_PROPERTY_NULL);
    UI_UpdateMenuMode();
    UpdateActiveMagicEffectIcons();
    SelectSavedMagic();
    StartSavedScripts(this);
    m_bIsSavingOrLoading = false;
    return true;
}

