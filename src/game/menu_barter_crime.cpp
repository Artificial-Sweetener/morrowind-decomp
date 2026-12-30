// Offering a merchant what was stolen from them. Function names are working
// names.
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/crime_event.h>
#include <game/faction.h>
#include <game/game_setting_ids.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuBarter_Actor;                  // 0x007d27ec
MobileActor* UI_GetServiceActor();                  // 0x005bfea0

const int GMST_BARTER_STOLEN_NOTICE = 0x22E;        // %s is the item

static inline int GetActorType(MobileActor* pActor) { return (unsigned char)pActor->m_cActorType; }
static inline Actor* GetNPCInstance(MobileActor* pActor) { return ((MobileNPC*)pActor)->m_pNPCInstance; }
static inline NPC* GetBaseNPC(NPCInstance* pInstance) { return pInstance->m_pNPC; }
static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

// Reports a theft by the player to everyone near the merchant and shows a notice.
void UI_ReportStolenBarterItem(PhysicalObject* pItem) {   // 0x005a67d0
    Element* pMenu = UI_FindMenu(g_idMenuBarter);
    if (pMenu) {
        PropertyKey kActor = *(PropertyKey*)&g_idMenuBarter_Actor;
        NPCInstance* pMerchant = (NPCInstance*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
        int iValue = pItem->GetValue();
        CrimeEvent kCrime;
        kCrime.m_pCriminal = (MobileActor*)g_pWorldController->GetMobilePlayer();
        kCrime.m_fTimestamp = (float)timeGetTime();
        kCrime.m_iType = CRIME_TYPE_THEFT;
        kCrime.m_strBountyKey = g_szEmptyString;
        *(NiPoint3*)kCrime.m_afPosition = *g_pWorldController->GetMobilePlayer()->GetReferencePosition();
        kCrime.m_pVictim = UI_GetServiceActor();
        if (pItem->GetStolenFlag(GetBaseNPC(pMerchant))) {
            if (GetActorType(UI_GetServiceActor()) == ACTOR_TYPE_NPC) {
                kCrime.m_pVictimFaction = GetNPCInstance(UI_GetServiceActor())->GetFaction();
                kCrime.m_pStolenFrom = GetBaseNPC((NPCInstance*)UI_GetServiceActor()->GetActorBase());
            } else {
                kCrime.m_pVictimFaction = 0;
                kCrime.m_pStolenFrom = 0;
            }
        } else if (pItem->GetStolenFlag(pMerchant->GetFaction())) {
            kCrime.m_pVictimFaction = pMerchant->GetFaction();
            kCrime.m_pStolenFrom = (Actor*)pMerchant->GetFaction();
        }
        kCrime.m_iStolenValue = iValue;
        GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(kCrime.m_pVictim, kCrime.m_pWitnesses);
        if (kCrime.m_pWitnesses->m_uiCount) AsStdList(kCrime.m_pCriminal->m_kCommittedCrimes).push_back(kCrime);
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, (const char*)g_pWorldController->GetGameSettingValue(GMST_BARTER_STOLEN_NOTICE), pItem->GetName());
        UI_ShowMessageBox(pcText, 0, true);
    }
}
