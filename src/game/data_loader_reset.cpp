// TES3::NonDynamicData: undoing what a game changed, before another one is
// loaded.
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/audio_controller.h>
#include <game/cell.h>
#include <game/class.h>
#include <game/creature.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/faction.h>
#include <game/game.h>
#include <game/global_setters.h>
#include <game/iterated_list.h>
#include <game/kill_counter.h>
#include <game/loading_bar.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/projectile_manager.h>
#include <game/record_type.h>
#include <game/reference.h>
#include <game/region.h>
#include <game/script.h>
#include <game/sound.h>
#include <game/stl_list.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

enum ResetSetting {
    GMST_sLoadingMessage9 = 0x258
};

// Bit of Cell::m_uiCellFlags: the world map has a marker for the cell.
const unsigned int CELL_FLAG_ON_WORLD_MAP = 0x20;

// These have methods of the classes that they derive from; see data_loader.h
// for why they are not there. Working names, unless noted.
struct LoadedInventory : public Inventory {
    void ResolveItems(NonDynamicData* pData, Object* pOwner);   // 0x00499bd0
};
struct LoadedActor : public Actor {
    void ResolveEquipment(NonDynamicData* pData);   // 0x00495110
};
struct ReloadedObject : public BaseObject {
    // Finds the record in the object's file and loads it again; false when it
    // is not there any more.
    bool ReloadFromFile();                  // 0x004ee940
};
// The list of every object, or of every spell.
struct ObjectList : public ReferenceList {
    Object* GetTail();                      // 0x004f1ac0
};
struct ListedObject : public Object {
    Object* GetPreviousInList();            // 0x006b6880
};
struct ResetData : public DataHandler {
    // Forgets where the player and the loaded cells are.
    void Reset();                           // 0x00484760
    void RemoveSounds(Reference* pReference);   // 0x0048c720: all of them without a reference
};
struct ResetWeather : public WeatherController {
    void ReleaseWeathers();                 // 0x004408e0
};
struct ResetWorld : public WorldController {
    void ResetGlobals();                    // 0x0040e8a0: the date and time
    void DeleteGlobalScripts();             // 0x0040f9f0
};
struct ResetMobs : public MobManager {
    void DeletePlayer();                    // 0x00563cd0
};
struct ResetJournal : public JournalHTML {
    ResetJournal();                         // 0x00414f60: JournalHTML's constructor
    ~ResetJournal();                        // 0x00414f90
};

void UI_SetLoadingText(const char* pcText);   // 0x005deef0
void UI_ClearQuickSlotsB();                 // 0x00608b10

// Counts a record as loaded, and returns the percentage that is done.
static inline int CountRecord() {
    g_pDataHandler->IncrementLoadedRecords(1);
    return (int)(g_pDataHandler->GetTotalLoadedRecordsFraction() * 100.0f);
}

static inline void ClearOnWorldMap(Cell* pCell) {
    *(unsigned char*)&pCell->m_uiCellFlags &= ~CELL_FLAG_ON_WORLD_MAP;
}

static inline bool HasInventory(BaseObject* pObject) {
    int iType = pObject->m_kObjectType.Get();
    return iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_CONTAINER || iType == OBJECT_TYPE_NPC;
}

void DataLoader::ResetAlteredStuff(bool bUnused) {   // 0x004c6dc0
    UI_ShowLoadingMenu("Loading...", 100.0f);
    UI_SetLoadingText((const char*)g_pWorldController->GetGameSettingValue(GMST_sLoadingMessage9));
    UI_ClearQuickSlotsB();
    g_pDataHandler->m_pWaterController->HideRipples();
    g_pDataHandler->UnloadCells(true);
    ((ResetData*)g_pDataHandler)->Reset();

    DebugTrace("ResetAlteredStuff()...Cleaning up...");
    g_pWorldController->DeactivateAllMobiles();
    g_pWorldController->m_pMobManager->RemoveAllMobs();
    g_pWorldController->m_pMobManager->m_pProjectileManager->ClearProjectileList();
    if (g_pWorldController->m_pMagicInstanceController) {
        NiNode* pSpellRoot = g_pWorldController->m_pMagicInstanceController->m_pWorldSpellRoot;
        g_pWorldController->m_pMagicInstanceController->RetireAll();
        g_pWorldController->m_pMagicInstanceController->ProcessInstances(0.0f);
        delete g_pWorldController->m_pMagicInstanceController;
        g_pWorldController->m_pMagicInstanceController = new MagicInstanceController;
        g_pWorldController->m_pMagicInstanceController->SetWorldSpellRoot(pSpellRoot);
    }
    g_pWorldController->ClearRecharger();
    g_pWorldController->m_pVFXManager->ResetOnNewScene();
    ((ResetWeather*)g_pWorldController->m_pWeatherController)->ReleaseWeathers();
    ((ResetWorld*)g_pWorldController)->ResetGlobals();
    delete (ResetJournal*)g_pWorldController->m_pJournalHTML;
    g_pWorldController->m_pJournalHTML = new ResetJournal;
    g_pWorldController->m_pPlayerKills->Clear();
    ((ResetWorld*)g_pWorldController)->DeleteGlobalScripts();
    g_pWorldController->m_pAudioController->FadeOutMusic(1000);
    g_pWorldController->m_pAudioController->StopMusic();
    ((ResetData*)g_pDataHandler)->RemoveSounds(0);

    m_kSoundsCriticalSection.Enter("FlushSoundBuffers");
    IteratedList::Node* p;
    for (p = m_pSounds->GetFirst(); p; p = m_pSounds->GetNext()) {
        Sound* pSound = (Sound*)p->m_pData;
        if (pSound->IsPlaying() || pSound->IsLooping()) pSound->Stop();
        pSound->Release(1);
    }
    m_kSoundsCriticalSection.Leave();
    g_pWorldController->InitializeAudio();
    g_pGame->ApplyAudioOptions(g_pWorldController->m_pAudioController);

    g_pWorldController->GetMobilePlayer()->SetVanityState(0);
    ActorAnimationController* pAnimation = g_pWorldController->GetMobilePlayer()->GetAnimationController();
    SetGlobalByte7D00C4(0);
    SetGlobalInt7D00CC(0);
    pAnimation->VirtualSlot04(GetDeltaTime());
    ((ResetMobs*)g_pWorldController->m_pMobManager)->DeletePlayer();
    m_pPlayerSaveGame = 0;

    DebugTrace("ResetAlteredStuff()...Building reload list...");
    int iPercent;
    int iTotal = 0;
    IteratedList kModified;
    IteratedList kOwners;      // of an inventory
    for (StlList::Node* pNode = m_pCells->GetHead(); pNode; pNode = m_pCells->GetNextNode(pNode)) {
        Cell* pCell = (Cell*)pNode->m_pData;
        if (pCell && (pCell->GetCellModified() || pCell->GetModified())) {
            kModified.AddTail(pCell);
            iTotal += pCell->GetReferenceCount() + 1;
        }
    }
    for (p = m_pFactions->GetFirst(); p; p = m_pFactions->GetNext()) {
        Faction* pFaction = (Faction*)p->m_pData;
        pFaction->ClearPlayerData();
        if (pFaction->GetModified()) kModified.AddTail(pFaction);
    }
    for (p = m_pDialogues->GetFirst(); p; p = m_pDialogues->GetNext()) {
        Dialogue* pDialogue = (Dialogue*)p->m_pData;
        if (pDialogue->GetModified()
            && (pDialogue->m_ucType == DIALOGUE_TOPIC || pDialogue->m_ucType == DIALOGUE_JOURNAL)) {
            iTotal += pDialogue->m_kInfos.GetCount() + 1;
        }
    }
    Object* pObject;
    for (pObject = ((ObjectList*)m_pSpells)->GetTail(); pObject; pObject = ((ListedObject*)pObject)->GetPreviousInList()) {
        if (pObject->GetModified()) kModified.AddTail(pObject);
    }
    for (pObject = ((ObjectList*)m_pObjects)->GetTail(); pObject; pObject = ((ListedObject*)pObject)->GetPreviousInList()) {
        if (pObject->IsBoundObject()) {
            IteratedList* pStolenFrom = pObject->GetStolenList();
            if (pStolenFrom) pStolenFrom->RemoveAll();
        }
        if (HasInventory(pObject)) {
            if (!pObject->IsActorInstance()) ((Actor*)pObject)->m_iCloneCount = 0;
            ((Actor*)pObject)->m_kInventory.DestroyAllItemData();
        }
        if (pObject->GetModified()) {
            kModified.AddTail(pObject);
            if (HasInventory(pObject)) {
                if (pObject->GetSourceMod()) {
                    kOwners.AddTail(pObject);
                    iTotal++;
                }
            }
        }
    }
    for (p = m_pRegions->GetFirst(); p; p = m_pRegions->GetNext()) {
        Region* pRegion = (Region*)p->m_pData;
        if (pRegion->GetModified()) kModified.AddTail(pRegion);
    }
    for (p = m_pClasses->GetFirst(); p; p = m_pClasses->GetNext()) {
        Class* pClass = (Class*)p->m_pData;
        if (pClass->GetModified()) kModified.AddTail(pClass);
    }
    for (p = m_pGlobals->GetFirst(); p; p = m_pGlobals->GetNext()) {
        BaseObject* pGlobal = (BaseObject*)p->m_pData;
        kModified.AddTail(pGlobal);
    }
    iTotal += m_pScripts->GetCount() + kModified.GetCount();
    g_pDataHandler->SetTotalRecords(iTotal, true);
    MoveLoadingBar(0.0f);

    DebugTrace("ResetAlteredStuff()...Resetting Dialogue...");
    ResetModifiedDialogues();
    DebugTrace("ResetAlteredStuff()...Resetting Transfered References...");
    for (p = kModified.GetFirst(); p; p = kModified.GetNext()) {
        Cell* pCell = (Cell*)p->m_pData;
        if (pCell->m_kObjectType.Get() != OBJECT_TYPE_CELL) break;
        pCell->ProcessMovedReferences();
        iPercent = CountRecord();
        MoveLoadingBar(iPercent);
    }

    DebugTrace("ResetAlteredStuff()...Reloading altered data...");
    for (p = kModified.GetFirst(); p; p = kModified.GetNext()) {
        BaseObject* pRecord = (BaseObject*)p->m_pData;
        TES3File* pFile;
        switch (pRecord->m_kObjectType.Get()) {
        case OBJECT_TYPE_CELL: {
            Cell* pCell = (Cell*)pRecord;
            if (pCell) {
                pCell->SetObjectModified(false);
                pCell->SetModified(false);
                ClearOnWorldMap(pCell);
                pCell->ClearFogOfWar();
                pCell->RemoveAllMapNotes();
                pCell->LoadWaterLevel();
                ((ReferenceLoader*)this)->ReloadReferences(pCell->GetTemporaryRefs());
                ((ReferenceLoader*)this)->ReloadReferences(&pCell->m_kPersistentRefs);
                ((ReferenceLoader*)this)->ReloadReferences(&pCell->m_kActors);
                pCell->DeleteMovedReferences();
            }
            break;
        }
        case OBJECT_TYPE_GLOBAL:
            pFile = pRecord->GetSourceMod();
            if (pFile && pFile != m_pSaveGameDuringLoadSave) {
                if (((ReloadedObject*)pRecord)->ReloadFromFile()) {
                    pRecord->SetObjectModified(false);
                } else {
                    ReportWarning("Unable to reload global '%s' from file '%s'.\n\nThis global will be deleted.\r\n",
                        pRecord->GetObjectID(), pFile->m_szFileName);
                    delete pRecord;
                    m_pGlobals->RemoveData(pRecord);
                }
            }
            break;
        case OBJECT_TYPE_REGION:
            pFile = pRecord->GetSourceMod();
            if (pFile && pFile != m_pSaveGameDuringLoadSave) {
                if (((ReloadedObject*)pRecord)->ReloadFromFile()) {
                    pRecord->SetObjectModified(false);
                    ((Region*)pRecord)->ResolveSleepCreature(this);
                } else {
                    ReportWarning("Unable to reload region '%s' from file '%s'.\n\nThis region will be deleted.\r\n",
                        pRecord->GetObjectID(), pFile->m_szFileName);
                    delete pRecord;
                    m_pRegions->RemoveData(pRecord);
                }
            } else {
                m_pRegions->RemoveData(pRecord);
                delete pRecord;
            }
            break;
        default:
            pFile = pRecord->GetSourceMod();
            if (pFile && pFile != m_pSaveGameDuringLoadSave) {
                if (pRecord->IsBoundObject() && pRecord->GetStolenList()) pRecord->GetStolenList()->RemoveAll();
                if (((ReloadedObject*)pRecord)->ReloadFromFile()) {
                    pRecord->ResolveInternalIDs(this);
                    pRecord->SetObjectModified(false);
                } else {
                    ReportWarning("Unable to reload object '%s' from file '%s'.\n\nThis object will be deleted.",
                        pRecord->GetObjectID(), pFile->m_szFileName);
                    m_pAllObjectsById->Remove(pRecord->GetObjectID());
                    delete pRecord;
                }
            } else if (!IsSourcelessObject(pRecord)) {
                RevertObject((Object*)pRecord);
                m_pAllObjectsById->Remove(pRecord->GetObjectID());
                delete pRecord;
            }
            break;
        case OBJECT_TYPE_FACTION:
            pFile = pRecord->GetSourceMod();
            if (pFile && pFile != m_pSaveGameDuringLoadSave) {
                if (((ReloadedObject*)pRecord)->ReloadFromFile()) {
                    ((Faction*)pRecord)->ResolveReactions(this);
                    pRecord->SetObjectModified(false);
                } else {
                    ReportWarning("Unable to reload faction '%s' from file '%s'.\n\nThis faction will be deleted.\r\n",
                        ((Faction*)pRecord)->m_acObjectID, pFile->m_szFileName);
                    delete pRecord;
                    m_pFactions->RemoveData(pRecord);
                }
            } else {
                m_pFactions->RemoveData(pRecord);
                delete pRecord;
            }
            break;
        case OBJECT_TYPE_CLASS:
            delete pRecord;
            m_pClasses->RemoveData(pRecord);
            break;
        }
        iPercent = CountRecord();
        MoveLoadingBar(iPercent);
    }

    for (p = m_pScripts->GetFirst(); p; p = m_pScripts->GetNext()) {
        Script* pScript = (Script*)p->m_pData;
        if (pScript) {
            if (!pScript->ReloadMachineCode()) {
                ReportWarning("Unable to reload script '%s' from file '%s'.\n\nThis script will be deleted.\r\n",
                    pScript->GetObjectID(), pScript->GetSourceMod()->m_szFileName);
                delete pScript;
                m_pScripts->RemoveNode(p);
            } else {
                pScript->SetSharedStrings(false);
            }
        }
        iPercent = CountRecord();
        MoveLoadingBar(iPercent);
    }

    DebugTrace("ResetAlteredStuff()...Initting reloaded containers...");
    for (p = kOwners.GetFirst(); p; p = kOwners.GetNext()) {
        Actor* pOwner = (Actor*)p->m_pData;
        int iType = pOwner->m_kObjectType.Get();
        switch (iType) {
        case OBJECT_TYPE_CONTAINER:
            ((LoadedInventory*)&pOwner->m_kInventory)->ResolveItems(this, pOwner);
            break;
        case OBJECT_TYPE_CREATURE:
        case OBJECT_TYPE_NPC:
            ((LoadedInventory*)&pOwner->m_kInventory)->ResolveItems(this, pOwner);
            if (pOwner->m_kEquipment.GetCount()) {
                ((LoadedActor*)pOwner)->ResolveEquipment(this);
            } else if (pOwner->IsActorInstance()) {
                if (iType == OBJECT_TYPE_NPC) {
                    ((NPC*)pOwner)->ReevaluateEquipment();
                } else {
                    ((Creature*)pOwner)->ReevaluateEquipment();
                }
            }
            break;
        }
        pOwner->SetObjectModified(false);
        iPercent = CountRecord();
        MoveLoadingBar(iPercent);
    }
    DebugTrace("ResetAlteredStuff()...Done!");
}
