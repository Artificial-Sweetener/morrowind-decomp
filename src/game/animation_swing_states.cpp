// ActorAnimationController::SwingAnimationStateMachine.
#include <stdio.h>
#include <stdlib.h>
#include <game/actor_animation_controller.h>
#include <game/anim_group.h>
#include <game/attack_state.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/sound.h>
#include <game/weapon.h>
#include <game/world_controller.h>

// The timings are of the upper body.
const int BODY_PART_UPPER = 1;

static inline bool IsNearZero(float f) {
    if (f > 0.0f) return f < 0.001f;
    return -f < 0.001f;
}

static inline unsigned char GetEffectsVolume(AudioController* pAudio) {
    return pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250;
}

// A swing that has been let go: the sound, the hit, and the follow-through,
// which depends on how far the swing was drawn back. A blow that will be
// blocked raises the target's shield in time for it.
void ActorAnimationController::SwingAnimationStateMachine() {   // 0x005415f0
    float fTiming = m_pAnimationData->m_afTiming[BODY_PART_UPPER];
    m_fAttackFollowTiming = -1.0f;
    switch (m_pMobileActor->m_kActionData.m_ucAnimStateAttack) {
    case ATTACK_STATE_SWING_DOWN: {
        if (fTiming < m_fMinAttackTiming) return;
        m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_HIT;
        EquipmentStack* pWeapon = m_pMobileActor->m_pReadiedWeapon;
        if (pWeapon && (pWeapon->m_pObject->GetType() == WEAPON_TYPE_CROSSBOW || pWeapon->m_pObject->GetType() == WEAPON_TYPE_BOW)) {
            Sound* pSound = g_pDataHandler->GetNonDynamicData()->FindSound("bowPull");
            if (pSound) pSound->Stop();
            pSound = g_pDataHandler->GetNonDynamicData()->FindSound("crossbowPull");
            if (pSound) pSound->Stop();
        } else if (m_pMobileActor->GetFlagWerewolf()) {
            char acSound[32];
            sprintf(acSound, "WolfSwing%d", rand() % 3 + 1);
            g_pDataHandler->AddSoundById(acSound, m_pMobileActor->m_pReference, 0,
                (int)(GetEffectsVolume(g_pWorldController->m_pAudioController) * (m_pMobileActor->m_kActionData.m_fAttackSwing * 0.02f + 0.98f)),
                m_pMobileActor->m_kActionData.m_fAttackSwing * 0.4f + 0.75f, 0);
        } else {
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundWeaponSwish, m_pMobileActor->m_pReference, 0,
                (int)(GetEffectsVolume(g_pWorldController->m_pAudioController) * (m_pMobileActor->m_kActionData.m_fAttackSwing * 0.02f + 0.98f)),
                m_pMobileActor->m_kActionData.m_fAttackSwing * 0.4f + 0.75f, false, 0);
        }
        // Let go early, the swing skips the part that it was not drawn back for.
        if (m_fMaxAttackTiming != 0.0f && !IsNearZero(m_fMaxAttackTiming) && fTiming < m_fMaxAttackTiming) {
            fTiming = (m_fMaxAttackTiming - fTiming) / (m_fMaxAttackTiming - m_fMinAttackTiming) * (m_fMinHitTiming - m_fMaxAttackTiming)
                + m_fMaxAttackTiming;
            m_fAttackFollowTiming = fTiming;
        }
        if (m_pMobileActor->m_kActionData.m_pHitTarget && m_pMobileActor->m_kActionData.m_bAttackWasBlocked) {
            fTiming = m_fHitTiming - fTiming;
            AnimationData* pTargetAnimation = m_pMobileActor->m_kActionData.m_pHitTarget->GetAnimationAttachment();
            float fBlockEnd = pTargetAnimation->GetActionTiming(ANIM_GROUP_SHIELD, 1);
            float fBlockTime = fBlockEnd - pTargetAnimation->GetActionTiming(ANIM_GROUP_SHIELD, 0);
            m_pMobileActor->m_kActionData.m_pHitTarget->GetAnimationController()->m_fRemainingBlockTime = fTiming - fBlockTime;
            m_pMobileActor->m_kActionData.m_pHitTarget->m_kActionData.m_ucBlockingState = 2;
        }
        break;
    }
    case ATTACK_STATE_SWING_HIT: {
        fTiming += g_pWorldController->GetDeltaTime();
        if (fTiming < m_fHitTiming) return;
        float fOver = fTiming - m_fHitTiming;
        int iFollow = 0;
        switch (m_pMobileActor->m_kActionData.m_ucPhysicalAttackType) {
        case 1:
            iFollow = 11;
            break;
        case 2:
            iFollow = 22;
            break;
        case 3:
            iFollow = 33;
            break;
        case 4:
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_FOLLOW_LIGHT;
            m_fHitTiming = m_pAnimationData->GetActionTiming(m_ucAttackAnimGroup, 14);
            break;
        case 5:
        case 6:
        case 7:
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_FOLLOW_LIGHT;
            m_fHitTiming = m_pAnimationData->GetActionTiming(m_ucAttackAnimGroup, 2);
            break;
        }
        if (iFollow) {
            if (m_pMobileActor->m_kActionData.m_fAttackSwing < 0.33f) {
                m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_FOLLOW_LIGHT;
            } else if (m_pMobileActor->m_kActionData.m_fAttackSwing < 0.66f) {
                m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_FOLLOW_MEDIUM;
                iFollow += 2;
            } else {
                m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_SWING_FOLLOW_HEAVY;
                iFollow += 4;
            }
            m_fAttackFollowTiming = m_pAnimationData->GetActionTiming(m_ucAttackAnimGroup, iFollow) + fOver;
            m_fHitTiming = m_pAnimationData->GetActionTiming(m_ucAttackAnimGroup, iFollow + 1);
        }
        m_pMobileActor->ApplyAttackFatigueCost();
        m_pMobileActor->CombatWeaponStrike();
        break;
    }
    case ATTACK_STATE_SWING_FOLLOW_LIGHT:
    case ATTACK_STATE_SWING_FOLLOW_MEDIUM:
    case ATTACK_STATE_SWING_FOLLOW_HEAVY:
        if (m_pAnimationData->GetCurrentGroup(BODY_PART_UPPER) != m_ucAttackAnimGroup
            || fTiming + g_pWorldController->GetDeltaTime() >= m_fHitTiming) {
            if (m_fAttachTiming != 0.0f) {
                if (m_pMobileActor->m_sReadiedAmmoCount) m_pMobileActor->LoadReadiedAmmo();
                m_fAttachTiming = 0.0f;
            }
            m_ucAttackAnimGroup = 0xFF;
            m_pMobileActor->m_kActionData.m_fSwingTimer = 0.0f;
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
            m_pMobileActor->m_kActionData.m_ucPhysicalAttackType = 0;
        }
        break;
    }
}
