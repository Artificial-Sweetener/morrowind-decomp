// TES3::WorldController (global at 0x007c67dc): global scripts, the
// recharger, event music, the calendar and frame timing.
#include <stdlib.h>
#include <game/audio_controller.h>
#include <game/cell_scene_node.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/magic.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/splash_controller.h>
#include <game/ui.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiNode.h>

// The list's cursor is restored, so callers can be iterating it.
void WorldController::AddGlobalScript(Script* pScript, Reference* pReference) {
    IteratedList::Node* pCursor = m_pGlobalScripts->m_pCursor;
    for (IteratedList::Node* p = m_pGlobalScripts->GetFirst(); p; p = m_pGlobalScripts->GetNext()) {
        if (((GlobalScript*)p->m_pData)->m_pScript == pScript) {
            m_pGlobalScripts->m_pCursor = pCursor;
            return;
        }
    }
    m_pGlobalScripts->m_pCursor = pCursor;
    GlobalScript* pGlobal = new GlobalScript;
    pGlobal->m_pScript = pScript;
    pGlobal->m_pReference = pReference;
    m_pGlobalScripts->AddTail(pGlobal);
    pScript->SetObjectModified(true);
}

// If the removed entry was under the cursor, the cursor goes back to the
// start of the list.
void WorldController::RemoveGlobalScript(Script* pScript) {
    IteratedList::Node* pCursor = m_pGlobalScripts->m_pCursor;
    for (IteratedList::Node* p = m_pGlobalScripts->GetFirst(); p; p = m_pGlobalScripts->GetNext()) {
        GlobalScript* pGlobal = (GlobalScript*)p->m_pData;
        if (pGlobal->m_pScript == pScript) {
            m_pGlobalScripts->RemoveData(pGlobal);
            if (pCursor == p) pCursor = m_pGlobalScripts->GetFirst();
            delete pGlobal;
            break;
        }
    }
    m_pGlobalScripts->m_pCursor = pCursor;
}

bool WorldController::IsGlobalScriptRunning(Script* pScript) {
    IteratedList::Node* pCursor = m_pGlobalScripts->m_pCursor;
    for (IteratedList::Node* p = m_pGlobalScripts->GetFirst(); p; p = m_pGlobalScripts->GetNext()) {
        if (((GlobalScript*)p->m_pData)->m_pScript == pScript) {
            m_pGlobalScripts->m_pCursor = pCursor;
            return true;
        }
    }
    m_pGlobalScripts->m_pCursor = pCursor;
    return false;
}

// The two calls (with the reference, or with 0) are merged into one call
// with a branch for its first argument.
void WorldController::ProcessGlobalScripts() {
    if (!(g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SCRIPTS_DISABLED)) {
        for (IteratedList::Node* p = m_pGlobalScripts->GetFirst(); p; p = m_pGlobalScripts->GetNext()) {
            GlobalScript* pGlobal = (GlobalScript*)p->m_pData;
            if (pGlobal->m_pReference) pGlobal->m_pScript->Execute(pGlobal->m_pReference, 0, 0, 0);
            else pGlobal->m_pScript->Execute(0, 0, 0, 0);
        }
    }
}

// The game time that the scene is animated by. Working name.
extern float g_fSimulationTime;   // 0x007c6708

void WorldController::EnterFrame() {   // 0x0040f610
    UpdateDeltaTime();
    m_pInputController->ReadState();
    UpdateEventMusic();
    ProcessGlobalScripts();
    if (m_bFlagMenuMode) return;
    g_pDataHandler->CreateMaps(0, 0);
    g_fSimulationTime += GetDeltaTime();
    g_pDataHandler->DisplayCells(g_fSimulationTime);
    ((CellSceneNode*)(NiNode*)m_kWorldCamera.m_spRoot)->Display(g_fSimulationTime, m_kWorldCamera.m_kCameraData.GetCamera());
    ((CellSceneNode*)(NiNode*)m_kArmCamera.m_spRoot)->Display(g_fSimulationTime, m_kArmCamera.m_kCameraData.GetCamera());
    m_pSplashController->Update(GetDeltaTime());
    m_pMagicInstanceController->ProcessInstances(GetDeltaTime());
    UpdateRechargingItems(GetDeltaTime());
}

// The saved references are still source IDs here, or -1 for none.
void WorldController::ResolveScriptReferences() {   // 0x0040fc40
    IteratedList* pScripts = g_pDataHandler->m_pNonDynamicData->m_pScripts;
    for (IteratedList::Node* p = pScripts->GetFirst(); p; p = pScripts->GetNext()) {
        IteratedList::Node* pCursor = pScripts->m_pCursor;
        ((Script*)p->m_pData)->ResolveReferences();
        pScripts->m_pCursor = pCursor;
    }
    for (p = m_pGlobalScripts->GetFirst(); p; p = m_pGlobalScripts->GetNext()) {
        GlobalScript* pGlobal = (GlobalScript*)p->m_pData;
        unsigned int uiSourceID = (unsigned int)pGlobal->m_pReference;
        Reference* pReference = 0;
        if (uiSourceID != -1) {
            pReference = g_pDataHandler->m_pNonDynamicData->ResolveReferenceBySourceID(uiSourceID);
            if (!pReference) {
                ReportWarning("Unable to locate reference for global script '%s'.", pGlobal->m_pScript->GetObjectID());
            }
        }
        pGlobal->m_pReference = pReference;
    }
}

float WorldController::GetGameHoursPassed() {
    return m_pGvarTimescale->m_fValue * m_fDeltaTime * 0.00027777778f;
}

MobilePlayer* WorldController::GetMobilePlayer() {
    if (m_pMobManager == NULL) return NULL;
    return m_pMobManager->GetMobilePlayer();
}

// Original quirk: the year goes from month 11 to month 1, though the months
// count from 0 elsewhere.
void WorldController::TickClock() {   // 0x0040ff50
    float fHour = m_pGvarTimescale->m_fValue * m_fDeltaTime * 0.00027777778f + m_pGvarGameHour->m_fValue;
    if (fHour > 24.0f) {
        fHour = 0.0f;
        m_pWeatherController->m_iDaysRemaining--;
        if (m_pWeatherController->m_iDaysRemaining < 0) m_pWeatherController->m_iDaysRemaining = 0;
        int iMonth = (int)m_pGvarMonth->m_fValue;
        int iMonthsToRespawn = (int)m_pGvarMonthsToRespawn->m_fValue;
        int iDay = (int)m_pGvarDay->m_fValue + 1;
        int iDaysPassed = (int)m_pGvarDaysPassed->m_fValue + 1;
        if (iDay > g_asDaysInMonth[iMonth]) {
            iDay = 1;
            iMonth++;
            if (iMonth >= 12) {
                iMonth = 1;
                m_pGvarYear->m_fValue = (int)m_pGvarYear->m_fValue + 1;
            }
            m_pGvarMonth->m_fValue = iMonth;
            iMonthsToRespawn--;
            if (iMonthsToRespawn == 0) {
                g_pDataHandler->m_pNonDynamicData->RespawnContainers();
                iMonthsToRespawn = g_pDataHandler->GetGameSetting(GMST_iMonthsToRespawn)->m_lValue;
            }
            m_pGvarMonthsToRespawn->m_fValue = iMonthsToRespawn;
        }
        m_pGvarDay->m_fValue = iDay;
        m_pGvarDaysPassed->m_fValue = iDaysPassed;
    } else if (fHour < 0.0f) {
        fHour = 0.0f;
    }
    m_pGvarGameHour->m_fValue = fHour;
}

void WorldController::SetCursorHidden(bool bHidden) {
    if (m_pNodeCursor) {
        m_pNodeCursor->SetAppCulled(bHidden || g_pWorldController->m_bCursorOff);
    }
}

void WorldController::ClearRecharger() {
    for (IteratedList::Node* p = m_pRechargingItems->GetFirst(); p; p = m_pRechargingItems->GetNext()) delete (RechargingItem*)p->m_pData;
    m_pRechargingItems->RemoveAll();
}

// An item is recharged once per enchantment and item data.
void WorldController::RechargerAddItem(Object* pItem, Enchantment* pEnchantment, ItemData* pItemData) {
    for (IteratedList::Node* p = m_pRechargingItems->GetFirst(); p; p = m_pRechargingItems->GetNext()) {
        RechargingItem* pRecharging = (RechargingItem*)p->m_pData;
        if (pRecharging->m_pEnchantment == pEnchantment && pRecharging->m_pItemData == pItemData) return;
    }
    RechargingItem* pRecharging = new RechargingItem;
    pRecharging->m_pEnchantment = pEnchantment;
    pRecharging->m_pItemData = pItemData;
    pRecharging->m_pItem = pItem;
    m_pRechargingItems->AddTail(pRecharging);
}

void UI_UpdateItemCharge(ItemData* pItemData, bool bFull);   // 0x005e1db0: working name; in the magic menu
void UI_SelectInventoryTile(InventoryTile* pTile, int iCount, Element* pElement);   // 0x005cbae0
bool UI_InventoryOnUpdateDrag(Element* pElement, int iProperty, int iData0, int iData1, Element* pSource);   // 0x005cb530

// A full item leaves the list. If nothing else sets it apart from a new one,
// its item data goes too.
void WorldController::UpdateRechargingItems(float fSeconds) {   // 0x004107f0
    float fPerSecond = g_pDataHandler->GetGameSetting(GMST_fMagicItemRechargePerSecond)->m_fValue;
    float fCharge = fPerSecond * fSeconds;
    for (IteratedList::Node* p = m_pRechargingItems->GetFirst(); p; p = m_pRechargingItems->GetNext()) {
        RechargingItem* pRecharging = (RechargingItem*)p->m_pData;
        pRecharging->m_pItemData->m_fCharge += fCharge;
        if (pRecharging->m_pItemData->m_fCharge >= pRecharging->m_pEnchantment->m_usMaxCharge) {
            pRecharging->m_pItemData->m_fCharge = pRecharging->m_pEnchantment->m_usMaxCharge;
            m_pRechargingItems->RemoveData(pRecharging);
            Actor* pPlayer = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
            if (!pPlayer->IsItemDataEquipped(pRecharging->m_pItemData)
                && IsItemDataStackable(pRecharging->m_pItemData, pRecharging->m_pItem, false)) {
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(pRecharging->m_pItem, pRecharging->m_pItemData, 2);
                if (pTile) {
                    UI_UpdateItemCharge(pRecharging->m_pItemData, true);
                    pTile->m_pItemData = 0;
                    UI_SelectInventoryTile(pTile, pTile->m_iCount, pTile->m_pElement);
                    UI_InventoryOnUpdateDrag(0, 0, 0, 0, 0);
                }
                g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kInventory.DeleteItemData(pRecharging->m_pItem, pRecharging->m_pItemData);
            }
            delete pRecharging;
        } else {
            UI_UpdateItemCharge(pRecharging->m_pItemData, false);
        }
    }
}

void WorldController::PlayEventMusic(const char* pcPath, bool bCrossfade) {
    if (m_pAudioController) {
        if (bCrossfade) {
            m_pAudioController->ChangeMusicTrack(pcPath, 1000, m_pAudioController->GetMusicVolume());
        } else {
            m_pAudioController->LoadMusic(pcPath);
            m_pAudioController->PlayMusic();
        }
        m_iMusicSituation = 2;
    }
}

float WorldController::GetSimulationTimestamp() {
    return (g_asCumulativeMonthDays[(int)m_pGvarMonth->m_fValue] + m_pGvarYear->m_fValue * 365.0 + m_pGvarDay->m_fValue) * 24.0 +
           m_pGvarGameHour->m_fValue;
}

void WorldController::UpdateDeltaTime() {
    DWORD uiNow = timeGetTime();
    m_uiSystemTimeMillis = uiNow;
    m_iFramesSinceLastFPSMeasure++;
    if (m_iFramesSinceLastFPSMeasure >= m_iFramesPerFPSMeasure) {
        m_fFramesPerSecond = (float)m_iFramesPerFPSMeasure * 1000.0f /
                             (float)(uiNow - m_uiLastFPSMeasureTimeMillis);
        if (m_fFramesPerSecond < m_fMinFPS) m_fFramesPerSecond = m_fMinFPS;
        if (m_fFramesPerSecond > m_fMaxFPS) m_fFramesPerSecond = m_fMaxFPS;
        m_fLightFlickerSimTicksToSimulate = m_fLightFlickerSimTickRate / m_fFramesPerSecond * 0.25f +
                                            m_fLightFlickerSimTicksSmoothed * 0.75f;
        m_fLightFlickerSimTicksSmoothed = m_fLightFlickerSimTicksToSimulate;
        m_iFramesSinceLastFPSMeasure = 0;
        m_uiLastFPSMeasureTimeMillis = uiNow;
    }
    int iSleepMillis = (int)(1000.0f / m_fMaxFPS - (float)(uiNow - m_uiLastFrameTimeMillis));
    if (iSleepMillis > 0) _sleep(iSleepMillis);
    m_fDeltaTime = (float)(m_uiSystemTimeMillis - m_uiLastFrameTimeMillis) * 0.001f;
    m_uiLastFrameTimeMillis = m_uiSystemTimeMillis;
    if (m_fDeltaTime > 0.2f) m_fDeltaTime = 0.2f;
}

void WorldController::UpdateTiming() {
    DWORD uiNow = timeGetTime();
    m_uiSystemTimeMillis = uiNow;
    m_uiLastFrameTimeMillis = uiNow;
    m_uiLastFPSMeasureTimeMillis = uiNow;
}

bool WorldController::RemoveExpiredCorpses(bool bAll) {   // 0x004119c0
    IteratedList* pTargets = GetMobilePlayer()->GetTargetActorList();
    for (IteratedList::Node* p = pTargets->GetFirst(); p; p = pTargets->GetNext()) {
        if (!IsActive((MobileActor*)p->m_pData)) pTargets->RemoveNode(p);
    }
    if (pTargets->GetCount() == 0) {
        GetMobilePlayer()->m_uiActorFlags &= ~MOBILE_FLAG_IN_COMBAT;
    }
    if (!m_pAllMobileActors) return false;
    bool bRemoved = false;
    p = m_pAllMobileActors->GetFirst();
    float fNow = g_pWorldController->m_pGvarDaysPassed->m_fValue * 24.0f + g_pWorldController->m_pGvarGameHour->m_fValue;
    while (p) {
        MobileActor* pActor = (MobileActor*)p->m_pData;
        p = p->m_pNext;
        if (pActor && !IsActive(pActor) && (bAll || pActor->IsCorpseExpired(fNow)) && pActor->m_pReference
            && pActor->m_pReference->Dispose(pActor->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD, false, false)) {
            bRemoved = true;
        }
    }
    return bRemoved;
}

// Leaving the simulation can take a mobile off the list; then it starts over.
void WorldController::DeactivateAllMobiles() {   // 0x00411b10
    if (!m_pAllMobileActors) return;
    IteratedList::Node* p = m_pAllMobileActors->GetFirst();
    while (p) {
        MobileActor* pActor = (MobileActor*)p->m_pData;
        p = p->m_pNext;
        if (IsActive(pActor)) {
            unsigned int uiCount = m_pAllMobileActors->GetCount();
            pActor->EnterLeaveSimulation(false);
            if (uiCount != m_pAllMobileActors->GetCount()) p = m_pAllMobileActors->GetFirst();
        }
    }
}
