// TES3::NonDynamicData: loading the records of the active masters, plugins and
// save game.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <game/active_file.h>
#include <game/actor.h>
#include <game/birthsign.h>
#include <game/cell.h>
#include <game/creature.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/faction.h>
#include <game/footstep_sounds.h>
#include <game/game_setting.h>
#include <game/iterated_list.h>
#include <game/land_texture.h>
#include <game/language.h>
#include <game/loading_bar.h>
#include <game/node_transform.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/quest.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/region.h>
#include <game/start_script.h>
#include <game/stl_list.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// They are here and not in game_setting_ids.h because more names there change
// the code of functions that never use them.
enum LoadFilesSetting {
    GMST_sLoadingMessage4 = 0x256,
    GMST_sMastPlugMismatchMsg = 0x260,
    GMST_sGeneralMastPlugMismatchMsg = 0x261
};

const unsigned int MAX_ACTIVE_FILES = 256;

int GetGameLanguage();                      // 0x004678f0: working name
void UI_SetLoadingText(const char* pcText);   // 0x005deef0
bool __cdecl AddMasterFiles(TES3File* pFile, StlList* pFiles, IteratedList* pDone);   // 0x004bb0b0

// These have methods of Inventory, Actor and DataHandler; see data_loader.h for
// why they are not there. Working names.
struct LoadedInventory : public Inventory {
    // Replaces the ids in the stacks by the items, and drops those that do not
    // exist.
    void ResolveItems(NonDynamicData* pData, Object* pOwner);   // 0x00499bd0
};
struct LoadedActor : public Actor {
    // Replaces the inventory positions in the equipment by the stacks there.
    void ResolveEquipment(NonDynamicData* pData);   // 0x00495110
};
struct CellPositions : public DataHandler {
    // Forgets where the player and the loaded cells are. Working name.
    void Reset();                           // 0x00484760
};

static TES3File* s_pFakeActiveFile;         // 0x007ca9a0: Morrowind.ini [General] FakeActiveFile

inline TES3File* NonDynamicData::GetGameFile(const char* pcName) {
    StlList::Node* p = m_pGameFiles->GetHead();
    if (pcName) {
        for (; p; p = m_pGameFiles->GetNextNode(p)) {
            TES3File* pFile = (TES3File*)p->m_pData;
            if (!_stricmp(pcName, pFile->m_szFileName)) return pFile;
        }
    }
    return 0;
}

const unsigned int MAP_PIXEL_BYTES = 512 * 512 * 3;

int DataLoader::LoadActiveFiles() {
    m_bIsModifyingMasters = true;
    g_pDataHandler->UnloadLoadedExteriorCells();
    g_pDataHandler->m_pCurrentInteriorCell = 0;
    ((CellPositions*)g_pDataHandler)->Reset();
    Clear();
    CreateBuiltInDialogues();
    if (m_bIsSavingOrLoading) {
        m_pSaveGameDuringLoadSave->ReadHeader();
        m_pSaveGameDuringLoadSave->CollectActiveMods2(m_pGameFiles, true);
    }
    char* pcText = g_kThreadSafeStringBuffer.Get();
    s_pFakeActiveFile = 0;
    if (!m_cUnknownB374 && GetPrivateProfileStringA("General", "FakeActiveFile", g_szEmptyString, pcText, 0x200, ".\\Morrowind.ini") && pcText[0]) {
        for (StlList::Node* p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
            TES3File* pFile = (TES3File*)p->m_pData;
            if (pFile) {
                if (!_stricmp(pFile->m_szFileName, pcText)) {
                    s_pFakeActiveFile = pFile;
                    pFile->SetToLoad(true);
                    ((ActiveFile*)s_pFakeActiveFile)->SetActive(true);
                } else {
                    ((ActiveFile*)pFile)->SetActive(false);
                    if (!pFile->GetFlag01()) pFile->SetToLoad(false);
                }
            }
        }
    }
    IteratedList kMasters;
    StlList::Node* p;
    for (p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
        TES3File* pFile = (TES3File*)p->m_pData;
        if (pFile->GetFlag01()) kMasters.AddTail(pFile);
        if (pFile->GetToLoad() && !AddMasterFiles(pFile, m_pGameFiles, &kMasters)) {
            m_bIsModifyingMasters = false;
            return 0;
        }
    }
    bool bOldSuppress = g_bSuppressWarningDialog;
    g_bSuppressWarningDialog = true;
    bool bMismatch = false;
    for (p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
        TES3File* pFile = (TES3File*)p->m_pData;
        if (pFile->GetToLoad()) {
            if (!pFile->GetFlag01() && !m_cUnknownB374 && pFile->HasAlteredMasters()) {
                bMismatch = true;
                sprintf(pcText, g_pDataHandler->GetGameSetting(GMST_sMastPlugMismatchMsg)->m_pcValue, pFile->m_szFileName);
                if (GetGameLanguage() == LANGUAGE_ENGLISH) {
                    ReportWarning(pcText);
                } else {
                    char* pcTranslated = g_kThreadSafeStringBuffer.GetSecondary();
                    GetPrivateProfileStringA("GeneralWarnings", "MasterMismatchWarning", pcText, pcTranslated, 0x200, ".\\Morrowind.ini");
                    ReportWarning(pcTranslated);
                }
            }
            if (pFile->GetFlag08()) {
                m_pSaveGameDuringLoadSave = pFile;
            } else {
                m_apActiveMods[m_uiActiveModCount] = pFile;
                m_uiActiveModCount++;
                ((ActiveFile*)pFile)->SetLoadIndex(m_uiActiveModCount);
                if (m_uiActiveModCount >= MAX_ACTIVE_FILES) ReportError("Too many selected files to compile!");
            }
        }
    }
    g_bSuppressWarningDialog = bOldSuppress;
    if (bMismatch) {
        char* pcMessage = g_kThreadSafeStringBuffer.Get();
        strcpy(pcMessage, g_pDataHandler->GetGameSetting(GMST_sGeneralMastPlugMismatchMsg)->m_pcValue);
        if (GetGameLanguage() == LANGUAGE_ENGLISH) {
            ReportWarning(pcMessage);
        } else {
            char* pcTranslated = g_kThreadSafeStringBuffer.GetSecondary();
            GetPrivateProfileStringA("GeneralWarnings", "GeneralMasterMismatchWarning", pcMessage, pcTranslated, 0x200, ".\\Morrowind.ini");
            ReportWarning(pcTranslated);
        }
    }
    if (m_pSaveGameDuringLoadSave) {
        m_apActiveMods[m_uiActiveModCount] = m_pSaveGameDuringLoadSave;
        m_uiActiveModCount++;
        ((ActiveFile*)m_pSaveGameDuringLoadSave)->SetLoadIndex(m_uiActiveModCount);
        if (m_uiActiveModCount >= MAX_ACTIVE_FILES) ReportError("Too many selected files to compile!");
    }
    CreateMapTexture();
    PixelData* pPixelData = ((SourceTexture*)(NiSourceTexture*)m_spMapTexture)->m_pPixelData;
    unsigned char* pucPixels = pPixelData->m_pucPixels + pPixelData->m_puiOffsets[0];
    for (unsigned int uiPixel = 0; uiPixel < MAP_PIXEL_BYTES; uiPixel += 3) {
        pucPixels[uiPixel] = 0x19;
        pucPixels[uiPixel + 1] = 0x24;
        pucPixels[uiPixel + 2] = 0x21;
    }
    CreateBuiltInObjects();
    unsigned int uiRecords = 0;
    unsigned int i;
    for (i = 0; i < m_uiActiveModCount; i++) {
        if (!m_apActiveMods[i]->Reopen(0, false)) ReportWarning("DataHandler: internal error");
        else uiRecords += m_apActiveMods[i]->m_uiCountRecords;
    }
    g_pDataHandler->SetTotalRecords(uiRecords, true);
    for (i = 0; i < m_uiActiveModCount; i++) {
        bool bFirst = false;
        if (i == 0) bFirst = true;
        if (!LoadRecords(m_apActiveMods[i], bFirst, 0)) {
            ReportWarning("DataHandler: unrecognized form\r\nLook in the %s file for more info.\r\n", "Warnings.txt");
        } else {
            for (IteratedList::Node* pNode = m_pLandTextures->GetFirst(); pNode; pNode = m_pLandTextures->GetNext()) {
                LandTexture* pTexture = (LandTexture*)pNode->m_pData;
                pTexture->m_iIndex = -1;
            }
        }
    }
    LoadBaseAnimations();
    ResolveRaceBodyParts();
    LoadFootstepSounds();
    ((GameSettingTable*)m_ppGameSettings)->ScaleSettings();
    delete g_pWorldController->m_pJournalController;
    g_pWorldController->m_pJournalController = 0;
    for (i = 0; i < 143; i++) m_akMagicEffects[i].ResolveLinks(this);
    IteratedList::Node* pNode;
    for (pNode = m_pRegions->GetFirst(); pNode; pNode = m_pRegions->GetNext()) {
        Region* pRegion = (Region*)pNode->m_pData;
        pRegion->ResolveSleepCreature(this);
    }
    for (pNode = m_pRaces->GetFirst(); pNode; pNode = m_pRaces->GetNext()) {
        Race* pRace = (Race*)pNode->m_pData;
        pRace->Race::ResolveInternalIDs(this);
    }
    for (pNode = m_pFactions->GetFirst(); pNode; pNode = m_pFactions->GetNext()) {
        Faction* pFaction = (Faction*)pNode->m_pData;
        pFaction->ResolveReactions(this);
    }
    for (pNode = m_pBirthsigns->GetFirst(); pNode; pNode = m_pBirthsigns->GetNext()) {
        Birthsign* pBirthsign = (Birthsign*)pNode->m_pData;
        pBirthsign->ResolveSpells(this);
    }
    for (pNode = m_pStartScripts->GetFirst(); pNode; pNode = m_pStartScripts->GetNext()) {
        StartScript* pStartScript = (StartScript*)pNode->m_pData;
        pStartScript->ResolveScript(this);
        if (!pStartScript->m_pScript) m_pStartScripts->RemoveNode(pNode);
    }
    bool bOnlyMasters = false;
    if (CountGameFiles(0) - CountGameFiles(4) == 1) bOnlyMasters = true;
    unsigned int uiObjects = m_pObjects->GetCount();
    if (!bOnlyMasters) uiObjects += m_pDialogues->m_uiCount;
    g_pDataHandler->SetTotalRecords(0, true);
    g_pDataHandler->SetTotalRecords(uiObjects, true);
    UI_ShowLoadingMenu((const char*)g_pWorldController->GetGameSettingValue(GMST_sLoadingMessage3), 0.0f);
    UI_SetLoadingText((const char*)g_pWorldController->GetGameSettingValue(GMST_sLoadingMessage4));
    if (!bOnlyMasters) SortDialoguesByNameLength();
    if (!g_pWorldController->m_pJournalController) g_pWorldController->m_pJournalController = new QuestList;
    for (pNode = m_pDialogues->GetFirst(); pNode; pNode = m_pDialogues->GetNext()) {
        Dialogue* pDialogue = (Dialogue*)pNode->m_pData;
        pDialogue->FreeLoadLinks((int)this);
    }
    Object* pObject;
    for (pObject = (Object*)m_pSpells->GetHead(); pObject; pObject = pObject->GetNextInList()) pObject->ResolveInternalIDs(this);
    for (pObject = (Object*)m_pObjects->GetHead(); pObject; pObject = pObject->GetNextInList()) {
        g_pDataHandler->IncrementLoadedRecords(1);
        MoveLoadingBar(g_pDataHandler->GetTotalLoadedRecordsFraction() * 100.0f);
        pObject->ResolveInternalIDs(this);
    }
    g_pDataHandler->SetTotalRecords(0, true);
    for (pObject = (Object*)m_pObjects->GetHead(); pObject; pObject = pObject->GetNextInList()) {
        int iType = pObject->m_kObjectType.Get();
        bool bModified;
        switch (iType) {
        case OBJECT_TYPE_CONTAINER:
            bModified = pObject->GetModified();
            ((LoadedInventory*)&((Actor*)pObject)->m_kInventory)->ResolveItems(this, pObject);
            pObject->SetObjectModified(bModified);
            break;
        case OBJECT_TYPE_CREATURE:
        case OBJECT_TYPE_NPC:
            bModified = pObject->GetModified();
            ((LoadedInventory*)&((Actor*)pObject)->m_kInventory)->ResolveItems(this, pObject);
            if (((Actor*)pObject)->m_kEquipment.m_uiCount) {
                ((LoadedActor*)pObject)->ResolveEquipment(this);
            } else if (pObject->IsActorInstance()) {
                if (iType == OBJECT_TYPE_NPC) ((NPC*)pObject)->ReevaluateEquipment();
                else ((Creature*)pObject)->ReevaluateEquipment();
            }
            pObject->SetObjectModified(bModified);
            break;
        }
    }
    for (p = m_pCells->GetHead(); p; p = m_pCells->GetNextNode(p)) ((Cell*)p->m_pData)->ResolveReferences(this);
    if (m_pPlayerSaveGame) {
        m_pPlayerSaveGame->ResolveInternalIDs(this);
        NiPoint3 kOrientation;
        kOrientation = m_pPlayerSaveGame->m_kOrientation;
        NiNode* pModel = m_pPlayerSaveGame->GetSceneGraphNode();
        pModel->UpdateProperties();
        pModel->UpdateEffects();
        pModel->Update(0.0f, false, true);
        NiMatrix3 kRotation(g_kIdentityMatrix);
        NiMatrix3 kTurn;
        kTurn.MakeXRotation(kOrientation.x);
        kRotation = kRotation * kTurn;
        kTurn.MakeYRotation(kOrientation.y);
        kRotation = kRotation * kTurn;
        kTurn.MakeZRotation(kOrientation.z);
        kRotation = kRotation * kTurn;
        NODE_TRANSFORM(pModel)->SetLocalPosition(m_pPlayerSaveGame->m_kPosition);
        NODE_TRANSFORM(pModel)->SetLocalRotation(kRotation);
    }
    DetachSaveGame();
    m_bIsModifyingMasters = false;
    if (s_pFakeActiveFile) {
        ((ActiveFile*)s_pFakeActiveFile)->SetActive(false);
        m_pSaveGameDuringLoadSave = 0;
        s_pFakeActiveFile = 0;
    }
    return 1;
}
