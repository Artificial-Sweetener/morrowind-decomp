// TES3::MobileActor: how much it wants to fight someone.
#include <string.h>
#include <game/combat_session.h>
#include <game/game_setting_ids.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/world_controller.h>

const int GMST_fFightDispMult = 0x4A1;
const int GMST_iWereWolfFightMod = 0x4DF;

// 100 for someone it is already fighting, or that one of its friends is, and for
// what a guard goes after. Otherwise the actor's fight setting, more when the
// target is close and less the better it likes it; anything below 100 is 0.
float MobileActor::GetActionWeightFight(MobileActor* pTarget) {   // 0x00530a20
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    if (GetFlagInCombat()) {
        IteratedList* pTargets = GetTargetActorList();
        // The empty list first: the other way round VC6 keeps the return in line.
        if (!pTargets->GetCount()) {
            if (m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_ATTACK) m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
            m_uiActorFlags &= ~MOBILE_FLAG_IN_COMBAT;
        } else if (pTargets->Contains(pTarget)) {
            return 100.0f;
        }
    }
    if (pTarget->m_aiEffectAttributes[EFFECT_ATTRIBUTE_INVISIBILITY] || pTarget->m_aiEffectAttributes[EFFECT_ATTRIBUTE_CHAMELEON] >= 75) return 0.0f;
    IteratedList::Node* pCursor = GetFriendlyActorList()->m_pCursor;
    for (IteratedList::Node* p = GetFriendlyActorList()->GetFirst(); p; p = GetFriendlyActorList()->GetNext()) {
        MobileActor* pFriend = (MobileActor*)p->m_pData;
        if (pFriend && pFriend != this) {
            if (pFriend == pTarget) {
                GetFriendlyActorList()->m_pCursor = pCursor;
                return 0.0f;
            }
            if (pFriend->GetFlagInCombat() && pFriend->GetTargetActorList()->Contains(pTarget)) {
                GetFriendlyActorList()->m_pCursor = pCursor;
                return 100.0f;
            }
        }
    }
    GetFriendlyActorList()->m_pCursor = pCursor;
    if (pTarget->GetFlagInCombat() && m_cActorType == ACTOR_TYPE_NPC
        && !stricmp(((NPCInstance*)((MobileNPC*)this)->m_pNPCInstance)->m_pNPC->GetClassID(), "guard")) {
        if (pTarget->m_cActorType == ACTOR_TYPE_CREATURE && pTarget->GetFriendsState224() == 1
            && pTarget->GetFriendlyActorList()->m_uiCount < 2) {
            return 100.0f;
        }
        if (pTarget->GetFlagWerewolf()
            || (pTarget->m_cActorType == ACTOR_TYPE_PLAYER && g_pWorldController->GetMobilePlayer()->IsKnownWerewolf())) {
            return 100.0f;
        }
        if (!GetActorBit(20) && pTarget == pPlayer) {
            MobilePlayer* pCriminal = g_pWorldController->GetMobilePlayer();
            if (pCriminal->GetBounty() && pCriminal->m_bBountySuspended
                && g_pWorldController->m_pGvarCharGenState->m_fValue == -1.0f) {
                return 100.0f;
            }
        }
    }
    if (!pPlayer->GetFriendlyActorList()->Contains(pTarget)) return 0.0f;
    float fFight = (float)m_iFight;
    if (m_cActorType == ACTOR_TYPE_NPC
        && (pTarget->GetFlagWerewolf()
            || (pTarget->m_cActorType == ACTOR_TYPE_PLAYER && g_pWorldController->GetMobilePlayer()->IsKnownWerewolf()))) {
        fFight += (float)g_pWorldController->GetGameSettingValue(GMST_iWereWolfFightMod);
    }
    if (fFight != 0.0f) {
        NiPoint3 kPosition = *GetReferencePosition();
        NiPoint3 kTarget = *pTarget->GetReferencePosition();
        float fDistance = GetPointDistance(&kPosition, &kTarget);
        if (GetMovementBit(MOVEMENT_BIT_FLYING) || GetMovementSwimming()) fDistance -= GetHeightDifference(&kPosition, &kTarget);
        float fBase = (float)g_pWorldController->GetGameSettingValue(GMST_iFightDistanceBase);
        fFight += fBase - g_pWorldController->GetFloatGameSetting(GMST_fFightDistanceMultiplier) * fDistance;
    }
    if (m_cActorType) {
        float fDislike = 50.0f - (float)((MobileNPC*)this)->GetDisposition();
        fFight += g_pWorldController->GetFloatGameSetting(GMST_fFightDispMult) * fDislike;
    }
    if (fFight < 100.0f) return 0.0f;
    return fFight;
}
