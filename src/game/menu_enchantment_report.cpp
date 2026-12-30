// Report an item offered to an enchanter after being stolen from the NPC or faction.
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

MobileActor* UI_GetServiceActor();

const int GMST_STOLEN_ITEM_NOTICE = 0x22E;

static inline int GetActorType(MobileActor* pActor) { return (unsigned char)pActor->m_cActorType; }
static inline Actor* GetNPCInstance(MobileActor* pActor) { return ((MobileNPC*)pActor)->m_pNPCInstance; }
static inline NPC* GetBaseNPC(NPCInstance* pInstance) { return pInstance->m_pNPC; }
static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

void UI_ReportStolenEnchantingItem(PhysicalObject* pItem, int) {
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (pMenu) {
        NPCInstance* pEnchanter = (NPCInstance*)UI_GetServiceActor()->GetActorBase();
        int iValue = pItem->GetValue();
        CrimeEvent kCrime;
        kCrime.m_pCriminal = (MobileActor*)g_pWorldController->GetMobilePlayer();
        kCrime.m_fTimestamp = (float)timeGetTime();
        kCrime.m_iType = CRIME_TYPE_THEFT;
        kCrime.m_strBountyKey = g_szEmptyString;
        *(NiPoint3*)kCrime.m_afPosition = *g_pWorldController->GetMobilePlayer()->GetReferencePosition();
        kCrime.m_pVictim = UI_GetServiceActor();
        if (pItem->GetStolenFlag(GetBaseNPC(pEnchanter))) {
            if (GetActorType(UI_GetServiceActor()) == ACTOR_TYPE_NPC) {
                kCrime.m_pVictimFaction = GetNPCInstance(UI_GetServiceActor())->GetFaction();
                kCrime.m_pStolenFrom = GetBaseNPC(pEnchanter);
            } else {
                kCrime.m_pVictimFaction = 0;
                kCrime.m_pStolenFrom = 0;
            }
        } else if (pItem->GetStolenFlag(pEnchanter->GetFaction())) {
            kCrime.m_pVictimFaction = pEnchanter->GetFaction();
            kCrime.m_pStolenFrom = (Actor*)pEnchanter->GetFaction();
        }
        kCrime.m_iStolenValue = iValue;
        GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(kCrime.m_pVictim, kCrime.m_pWitnesses);
        if (kCrime.m_pWitnesses->m_uiCount) AsStdList(kCrime.m_pCriminal->m_kCommittedCrimes).push_back(kCrime);

        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, (const char*)g_pWorldController->GetGameSettingValue(GMST_STOLEN_ITEM_NOTICE), pItem->GetName());
        UI_ShowMessageBox(pcText, 0, true);
    }
}
