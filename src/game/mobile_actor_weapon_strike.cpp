// TES3::MobileActor: a melee swing reaching its target.
#include <list>
#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>
#include <game/armor.h>
#include <game/audio_controller.h>
#include <game/combat_session.h>
#include <game/creature.h>
#include <game/crime_event.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/npc.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/weapon.h>
#include <game/world_controller.h>

#define GMST_fHandtoHandHealthPer 0x405
#define GMST_fCombatKODamageMult 0x407
#define GMST_fCombatCriticalStrikeMult 0x408
#define GMST_sTargetCriticalStrike 0x4BF

const int PHYSICAL_ATTACK_PROJECTILE = 4;

void UI_PrintConsoleLine(const char* pcText, bool bDefaultColour);   // 0x005b2c20

// CountsHitAsHostile, GetFriendsState224 and SetFriendsState224 as this file inlines them.
static inline bool CountsAsHostile(MobileActor* pActor, MobileActor* pOther) {
    if (pActor->m_cActorType == ACTOR_TYPE_PLAYER && pOther->m_cActorType != ACTOR_TYPE_PLAYER) {
        if (pActor->GetFriendlyActorList()->Contains(pOther) && pOther->m_cFriendlyFireHitCount < 4) {
            if (pOther->m_cFriendlyFireHitCount++ < 3) return false;
        }
        return true;
    }
    if (pActor->GetTargetActorList()->Contains(pOther)) return true;
    return false;
}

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

static inline void SetFriendsState(MobileActor* pActor, int iState) {
    IteratedList* pFriends = pActor->GetFriendlyActorList();
    IteratedList::Node* pSavedCursor = pFriends->m_pCursor;
    for (IteratedList::Node* pNode = pFriends->GetFirst(); pNode; pNode = pFriends->GetNext()) {
        MobileActor* pFriend = (MobileActor*)pNode->m_pData;
        if (pFriend && pFriend->IsActiveInline() && pFriend->m_cUnknown224 != 3) pFriend->m_cUnknown224 = iState;
    }
    pFriends->m_pCursor = pSavedCursor;
}

static inline signed char ActorTypeOf(MobileActor* pActor) { return pActor->m_cActorType; }

static inline BaseObject* GetObject(EquipmentStack* pStack) { return pStack->m_pObject; }

static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

static inline AudioController* GetAudioController(WorldController* pWorld) { return pWorld->m_pAudioController; }

static inline unsigned char GetEffectsVolume(AudioController* pAudio) {
    return pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250;
}

static inline bool ShowsCombatStats() {
    return g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_COMBAT_STATS;
}

// Hitting someone who has done nothing is a crime, for everyone who noticed. A
// blow that a shield stops wears the shield; otherwise a fist tires whoever is
// on their feet, and anything else hurts.
void MobileActor::CombatWeaponStrike() {   // 0x00556f40
    if (IsDyingOrDeadAnim()) return;
    if (m_kActionData.m_ucPhysicalAttackType == PHYSICAL_ATTACK_PROJECTILE) {
        OnReleaseProjectile();
        if (!m_pReadiedWeapon) return;
        if (((Weapon*)m_pReadiedWeapon->m_pObject)->m_cWeaponType == WEAPON_TYPE_THROWN) return;
        DamageReadiedWeapon();
        return;
    }
    MobileActor* pTarget = m_kActionData.m_pHitTarget;
    float fRange = 0.0f;
    if (!pTarget || !IsInStrikingRange(this, pTarget, &fRange, 0)) return;
    bool bHostile = CountsAsHostile(this, pTarget);
    if (bHostile) {
        if (!GetFlagInCombat() || !pTarget->GetFlagInCombat()) AlertAlliesAgainst(this, pTarget);
        int iTargetState = GetFriendsState(pTarget);
        if (GetFriendsState(this) != 2 && iTargetState == -1 && !pTarget->GetFlagWerewolf()) {
            MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
            if (ActorTypeOf(pTarget) && GetFriendlyActorList()->Contains(pPlayer)) {
                pTarget->m_uiActorFlags |= MOBILE_FLAG_ATTACKED;
            }
            SetFriendsState(pTarget, 0);
            SetFriendsState(this, 1);
            CrimeEvent kCrime;
            kCrime.m_pCriminal = this;
            kCrime.m_fTimestamp = (float)timeGetTime();
            kCrime.m_iType = CRIME_TYPE_ATTACK;
            kCrime.m_strBountyKey = g_szEmptyString;
            *(NiPoint3*)kCrime.m_afPosition = *GetReferencePosition();
            kCrime.m_pVictim = pTarget;
            if (ActorTypeOf(pTarget) == ACTOR_TYPE_NPC) kCrime.m_pVictimFaction = ((MobileNPC*)pTarget)->m_pNPCInstance->GetFaction();
            if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectAttack(this)) {
                GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(this, kCrime.m_pWitnesses);
            }
            if (!GetProcessManager(g_pWorldController->m_pMobManager)->DetectByActor(pTarget, this)) {
                pTarget->m_uiActorFlags |= MOBILE_FLAG_CRITTABLE;
            }
            kCrime.m_pWitnesses->AddTail(pTarget->m_pAIPlanner);
            if (kCrime.m_pWitnesses->m_uiCount) AsStdList(m_kCommittedCrimes).push_back(kCrime);
        }
    }
    float fDamage = m_kActionData.m_fPhysicalDamage;
    float fSwing = m_kActionData.m_fAttackSwing;
    if (fDamage == 0.0f && ActorTypeOf(this) == ACTOR_TYPE_PLAYER) {
        g_pDataHandler->AddSound(g_pWorldController->m_pSoundMiss, GetReference(), 0,
            GetEffectsVolume(GetAudioController(g_pWorldController)), 1.0f, false, 0);
    }
    if (pTarget->IsKnockedDown() || pTarget->IsKnockedOut()) {
        fDamage *= g_pWorldController->GetFloatGameSetting(GMST_fCombatKODamageMult);
    }
    if (pTarget->GetFlagCrittable()) {
        fDamage *= g_pWorldController->GetFloatGameSetting(GMST_fCombatCriticalStrikeMult);
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        sprintf(pcBuffer, (const char*)g_pWorldController->GetGameSettingValue(GMST_sTargetCriticalStrike), pTarget->GetActorBase()->GetName());
        UI_ShowMessageBox(pcBuffer, 0, true);
    }
    if (m_kActionData.m_bAttackWasBlocked) {
        EquipmentStack* pShield = pTarget->m_pReadiedShield;
        if (pShield && GetObject(pShield)) {
            switch (((Armor*)GetObject(pShield))->GetWeightClass()) {
            case 0:
                g_pDataHandler->AddSound(g_pWorldController->m_pSoundLightArmorHit, GetReference(), 0,
                    GetEffectsVolume(GetAudioController(g_pWorldController)) - (unsigned char)(m_kActionData.m_fAttackSwing * -10.0f) - 10,
                    1.0f, false, 0);
                break;
            case 1:
                g_pDataHandler->AddSound(g_pWorldController->m_pSoundMediumArmorHit, GetReference(), 0,
                    GetEffectsVolume(GetAudioController(g_pWorldController)) - (unsigned char)(m_kActionData.m_fAttackSwing * -10.0f) - 10,
                    1.0f, false, 0);
                break;
            case 2:
                g_pDataHandler->AddSound(g_pWorldController->m_pSoundHeavyArmorHit, GetReference(), 0,
                    GetEffectsVolume(GetAudioController(g_pWorldController)) - (unsigned char)(m_kActionData.m_fAttackSwing * -10.0f) - 10,
                    1.0f, false, 0);
                break;
            default:
                DebugTrace("Object worn is NOT armor! %s", GetObject(pShield)->GetObjectID());
                break;
            }
            pTarget->ApplyShieldWear(fDamage);
        }
        pTarget->ApplyBlockFatigueCost(GetWeaponSwingWeightProduct());
        if (ShowsCombatStats()) {
            char* pcBuffer = g_kThreadSafeStringBuffer.Get();
            const char* pcTarget = pTarget->GetReference()->GetBaseObject()->GetObjectID();
            const char* pcAttacker = GetReference()->GetBaseObject()->GetObjectID();
            sprintf(pcBuffer, "%s (Block %.0f) by %s", pcAttacker, fDamage, pcTarget);
            UI_PrintConsoleLine(pcBuffer, false);
        }
    } else if ((m_cActorType || (((CreatureInstance*)GetActorBase())->m_pCreature->m_uiActorFlags & CREATURE_FLAG_BIPED)) && !m_pReadiedWeapon) {
        if (!GetFlagWerewolf() && pTarget->IsNotKnockedDownOrOut() && pTarget->m_aiEffectAttributes[EFFECT_ATTRIBUTE_PARALYZE] <= 0) {
            float fFatigueDamage = pTarget->ApplyFatigueDamage(fDamage, fSwing, !bHostile);
            if (fFatigueDamage != 0.0f && ActorTypeOf(this) == ACTOR_TYPE_PLAYER) {
                float fProgress = g_pDataHandler->GetNonDynamicData()->GetSkill(SKILL_HAND_TO_HAND)->m_afProgressActions[0];
                g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_HAND_TO_HAND, fProgress);
            }
            if (ShowsCombatStats()) {
                char* pcBuffer = g_kThreadSafeStringBuffer.Get();
                const char* pcTarget = pTarget->GetReference()->GetBaseObject()->GetObjectID();
                const char* pcAttacker = GetReference()->GetBaseObject()->GetObjectID();
                sprintf(pcBuffer, "%s hit (Fatigue: %.0f/%.0f) %s", pcAttacker, fDamage, fFatigueDamage, pcTarget);
                UI_PrintConsoleLine(pcBuffer, false);
            }
        } else {
            ApplyPhysicalHit(this, pTarget, g_pWorldController->GetFloatGameSetting(GMST_fHandtoHandHealthPer) * fDamage, fSwing, 0, !bHostile);
        }
    } else {
        ApplyPhysicalHit(this, pTarget, fDamage, fSwing, 0, !bHostile);
    }
    pTarget->m_uiActorFlags &= ~MOBILE_FLAG_CRITTABLE;
    DamageReadiedWeapon();
}
