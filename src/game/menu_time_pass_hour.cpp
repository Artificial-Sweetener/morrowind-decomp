// Passing an hour of rest, waiting, travel or jail, and the creatures that can
// interrupt sleep. Function names are working names.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/leveled_list.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_place.h>
#include <game/object_type.h>
#include <game/projectile_manager.h>
#include <game/reference.h>
#include <game/region.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

// The world controller's and the player's functions only this file calls.
struct HourWorld {
    void UpdateEnvironmentLightingWeather();    // 0x004100d0 (MWSE)
};
struct HourPlayer {
    void ClearUnknown5BA();                     // 0x0056b5c0: MobilePlayer +0x5BA
};

extern int g_iUnknown7BC068;                    // 0x007bc068: the hour of rest that is interrupted, -1 for none
extern int g_iSleepCreatureCount;               // 0x007d7530: working name

void UI_RequestClearHelpMenu();                 // 0x00595e20
void UI_EndTimePass();                          // 0x00634fa0

static inline void UI_StopResting() {
    ((HourPlayer*)g_pWorldController->GetMobilePlayer())->ClearUnknown5BA();
    g_pWorldController->GetMobilePlayer()->WakeUp();
    g_pWorldController->RemoveExpiredCorpses(false);
    g_pWorldController->GetMobilePlayer()->m_iRestHoursRemaining = 0;
    UI_EndTimePass();
}

void UI_PassHour(bool bUpdateWeather) {         // 0x006350b0
    g_pWorldController->m_pGvarGameHour->m_fValue += 1.0f;
    g_pWorldController->TickClock();
    if (bUpdateWeather) ((HourWorld*)g_pWorldController)->UpdateEnvironmentLightingWeather();
    UI_RequestClearHelpMenu();
    g_pWorldController->ProcessGlobalScripts();
    if (!g_pWorldController->GetMobilePlayer()->IsDyingOrDeadAnim()) {

    IteratedList* pMobiles = g_pWorldController->m_pAllMobileActors;
    IteratedList::Node* pNode = pMobiles->GetFirst();
    while (pNode) {
        MobileActor* pMobile = (MobileActor*)pNode->m_pData;
        if (pMobile->m_pReference) {
            if (!g_pWorldController->GetMobilePlayer()->m_bWaiting) pMobile->RestHour(false);
            else pMobile->RestHour(true);
        }
        pNode = pMobiles->GetNext();
    }

    if (g_iUnknown7BC068 != -1 && !g_pWorldController->GetMobilePlayer()->m_bInJail && !UI_FindMenu(g_idMenuMessage)
        && g_pWorldController->GetMobilePlayer()->m_iRestHoursRemaining <= g_iUnknown7BC068) {
        bool bPlaced = false;
        Reference* pReference = new Reference();
        Cell* pCell = g_pDataHandler->GetCurrentCell();
        if (pCell->GetRegion()) {
            while (g_iSleepCreatureCount > 0) {
                LeveledCreature* pCreature = pCell->GetRegion()->m_pSleepCreature;
                if (pCreature) {
                    PhysicalObject* pObject = (PhysicalObject*)pCreature->Resolve();
                    NiPoint3 kOrientation;
                    kOrientation = g_pWorldController->GetMobilePlayer()->GetReference()->m_kOrientation;
                    g_pWorldController->GetMobilePlayer()->GetReferencePosition();
                    if (pObject) {
                        pReference->GetPlacement()->m_pBaseObject = pObject;
                        pReference->GetSceneGraphNode();
                        pObject = pReference->GetPlacement()->m_pBaseObject;
                        NiPoint3 kPosition;
                        GetPlacePositionNearPlayer(&kPosition, pObject, 256.0f, 0);
                        g_pDataHandler->GetNonDynamicData()->PlaceReference(pObject, &kPosition, &kOrientation, bPlaced, pReference, pCell);
                        pReference->EnsureScriptDataIsInstanced();
                        pCell->InsertReference(pReference);
                        int iType = pReference->GetPlacement()->m_pBaseObject->m_kObjectType.Get();
                        if (iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_NPC) {
                            g_pWorldController->m_pMobManager->AddMob(pReference);
                            MobileObject* pMobileObject = pReference->GetAttachedMobileObject();
                            if (pMobileObject && pMobileObject->IsActor()) pMobileObject->EnterLeaveSimulation(true);
                        }
                        UI_StopResting();
                        UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x36A), 0, true);
                        return;
                    }
                } else {
                    g_iSleepCreatureCount--;
                }
            }
        }
    }

    g_pWorldController->UpdateRechargingItems(3600.0f / g_pWorldController->m_pGvarTimescale->GetFloatValue());
    g_pWorldController->m_pMagicInstanceController->ProcessHour();
    g_pWorldController->m_pVFXManager->Update();
    g_pWorldController->m_pMobManager->m_pProjectileManager->ClearProjectileList();
    g_pWorldController->m_pMobManager->m_pProcessManager->UpdateAIOneHour();
    int iHours = g_pWorldController->GetMobilePlayer()->m_iRestHoursRemaining - 1;
    g_pWorldController->GetMobilePlayer()->m_iRestHoursRemaining = iHours;
    } else {
        UI_StopResting();
    }
}
