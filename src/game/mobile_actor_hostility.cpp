// MobileActor: who is an enemy, and getting hurt.
#include <windows.h>
#include <mmsystem.h>
#include <game/anim_group.h>
#include <game/animation_data.h>
#include <game/attack_state.h>
#include <game/crime_event.h>
#include <game/iterated_list.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/npc.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

const int GMST_fKnockDownMult = 0x457;
const int GMST_iKnockDownOddsBase = 0x458;
const int GMST_iKnockDownOddsMult = 0x459;

const int ANIM_GROUP_HIT_1 = 0x13;
const int ANIM_GROUP_SWIM_HIT_3 = 0x1A;

bool MobileActor::CountsHitAsHostile(MobileActor* pAttacker) {
    if (m_cActorType == ACTOR_TYPE_PLAYER && pAttacker->m_cActorType != ACTOR_TYPE_PLAYER) {
        if (GetFriendlyActorList()->Contains(pAttacker) && pAttacker->m_cFriendlyFireHitCount < 4) {
            if (pAttacker->m_cFriendlyFireHitCount++ < 3) return false;
        }
        return true;
    }
    return GetTargetActorList()->Contains(pAttacker) ? true : false;
}

void MobileActor::TakeDamage(float fDamage, bool bIsPlayerAttack) {
    if (IsDyingOrDeadAnim()) return;
    if (m_cActorType == ACTOR_TYPE_PLAYER && (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_GOD_MODE)) return;
    HitStunTestAndReportCrime(fDamage, ApplyHealthDamage(fDamage, bIsPlayerAttack, true, true));
}

// GetFriendsState224 as this file inlines it.
static inline int GetFriendsState(MobileActor* pActor) {
    IteratedList* pFriends = pActor->GetFriendlyActorList();
    IteratedList::Node* pSavedCursor = pFriends->m_pCursor;
    IteratedList::Node* pNode = pFriends->GetFirst();
    if (pNode) {
        do {
            MobileActor* pFriend = (MobileActor*)pNode->m_pData;
            if (pFriend && pFriend->IsActiveInline()) {
                pFriends->m_pCursor = pSavedCursor;
                return pFriend->m_cUnknown224;
            }
            pNode = pFriends->GetNext();
        } while (pNode);
    }
    pFriends->m_pCursor = pSavedCursor;
    return -1;
}

static inline bool IsEmpty(IteratedList* pList) { return pList->m_uiCount == 0; }

static inline bool IsNPC(MobileActor* pActor) { return pActor->m_cActorType == ACTOR_TYPE_NPC; }

static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

static inline IteratedList* GetWitnesses(CrimeEvent& kCrime) { return kCrime.m_pWitnesses; }

static inline void RemoveTarget(MobileActor* pActor, MobileActor* pTarget) {
    pActor->GetTargetActorList()->RemoveData(pTarget);
}

// A blow the actor survives makes it stagger, or knocks it down when it is hard
// and the agility low. A killing blow by the player on someone who had not been
// fighting it is a murder, for those who see it.
void MobileActor::HitStunTestAndReportCrime(float fDamage, bool bWasKillingBlow) {   // 0x00557840
    if (!bWasKillingBlow) {
        if (fDamage > 0.0f && IsNotKnockedDownOrOut()
            && (GetAnimationAttachment()->GetCurrentGroup(0) < ANIM_GROUP_HIT_1
                || GetAnimationAttachment()->GetCurrentGroup(0) > ANIM_GROUP_SWIM_HIT_3)) {
            int iRoll = TES3_Rand(0) % 100;
            Statistic* pAgility = &m_akAttributes[ATTRIBUTE_AGILITY];
            float fAgility = pAgility->GetCurrent();
            if (g_pWorldController->GetFloatGameSetting(GMST_fKnockDownMult) * fAgility <= fDamage) {
                if ((float)iRoll >= (float)g_pWorldController->GetGameSettingValue(GMST_iKnockDownOddsBase)
                        + pAgility->GetCurrent() * (float)g_pWorldController->GetGameSettingValue(GMST_iKnockDownOddsMult) * 0.01f) {
                    g_pWorldController->m_pMagicInstanceController->InterruptCasting(m_pReference);
                    m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_KNOCKED_DOWN;
                    return;
                }
            }
            if (m_cActorType == ACTOR_TYPE_CREATURE) {
                int iState = m_kActionData.m_ucAnimStateAttack;
                if (iState == ATTACK_STATE_SWING_UP || iState == ATTACK_STATE_SWING_DOWN || iState == ATTACK_STATE_SWING_HIT
                    || iState == ATTACK_STATE_SWING_FOLLOW_LIGHT || iState == ATTACK_STATE_SWING_FOLLOW_MEDIUM
                    || iState == ATTACK_STATE_SWING_FOLLOW_HEAVY || iState == ATTACK_STATE_CASTING
                    || iState == ATTACK_STATE_CASTING_FOLLOW || iState == ATTACK_STATE_PICKING_PROBING) {
                    return;
                }
            }
            m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_KNOCK_DOWN;
        }
    } else {
        MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
        if ((GetFriendsState(this) == 0 || GetFriendsState(this) == 2 || GetFriendsState(this) == -1) && m_cActorType
            && (GetTargetActorList()->Contains(pPlayer) || IsEmpty(GetTargetActorList())) && !GetFlagWerewolf()
            && !(m_cActorType == ACTOR_TYPE_PLAYER && g_pWorldController->GetMobilePlayer()->IsKnownWerewolf())) {
            m_cUnknown224 = 3;
            CrimeEvent kCrime;
            kCrime.m_pCriminal = pPlayer;
            kCrime.m_fTimestamp = (float)timeGetTime();
            kCrime.m_iType = CRIME_TYPE_KILLING;
            kCrime.m_strBountyKey = g_szEmptyString;
            *(NiPoint3*)kCrime.m_afPosition = *GetReferencePosition();
            kCrime.m_pVictim = this;
            if (IsNPC(kCrime.m_pVictim)) kCrime.m_pVictimFaction = ((MobileNPC*)this)->GetNPCInstance()->GetFaction();
            if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectAttack(pPlayer)) {
                GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(pPlayer, GetWitnesses(kCrime));
            }
            if (GetWitnesses(kCrime)->GetCount()) AsStdList(m_kCommittedCrimes).push_back(kCrime);
            RemoveTarget(pPlayer, this);
            if (!pPlayer->GetTargetActorList()->GetCount()) pPlayer->StopCombat(false);
        }
    }
}

bool MobileActor::PickNewTarget() {
    m_kActionData.SetTarget(0, 0);
    IteratedList::Node* pCursor = GetTargetActorList()->m_pCursor;
    for (IteratedList::Node* p = GetTargetActorList()->GetFirst(); p; p = GetTargetActorList()->GetNext()) {
        MobileActor* pActor = (MobileActor*)p->m_pData;
        if (IsValidCombatTarget(pActor, true)) {
            m_kActionData.SetTarget(pActor, 0);
            break;
        }
    }
    GetTargetActorList()->m_pCursor = pCursor;
    return m_kActionData.m_pTarget ? true : false;
}
