// MobileActor: the readied weapon's damage range for the current attack,
// and fatigue damage from hand-to-hand hits.
#include <game/attack_state.h>
#include <game/audio_controller.h>
#include <game/animation_data.h>
#include <game/combat_session.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/weapon.h>
#include <game/world_controller.h>
#include <game/util.h>

int MobileActor::GetWeaponAttackMin() {
    if (m_pReadiedWeapon) {
        switch (m_kActionData.m_ucPhysicalAttackType) {
        case 1:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucSlashMin;
        case 3:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucThrustMin;
        case 2:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucChopMin;
        case 4:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucChopMin;
        }
    }
    return 0;
}

int MobileActor::GetWeaponAttackMax() {
    if (m_pReadiedWeapon) {
        switch (m_kActionData.m_ucPhysicalAttackType) {
        case 1:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucSlashMax;
        case 3:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucThrustMax;
        case 2:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucChopMax;
        case 4:
            return ((Weapon*)m_pReadiedWeapon->m_pObject)->m_ucChopMax;
        }
    }
    return 0;
}

float MobileActor::ApplyFatigueDamage(float fDamage, float fSwing, bool bAlwaysPlayHitVoice) {
    if (IsDyingOrDeadAnim() || fDamage <= 0.001f) {
        if (bAlwaysPlayHitVoice) PlayVoiceover(4);
        return 0.0f;
    }
    // Swing strength scales the hit sound. Fatigue drops by the full damage.
    if (fDamage * 0.5f > 0.0f) {
        fSwing = fSwing * 0.02f + 0.98f;
    } else {
        fSwing = 1.0f;
    }
    int iSound = TES3_Rand(0);
    WorldController* pController = g_pWorldController;
    if (iSound & 1) {
        AudioController* pAudio = pController->m_pAudioController;
        g_pDataHandler->AddSound(pController->m_pSoundHandToHandHit, m_pReference, 0,
            (int)((unsigned char)(pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250) * fSwing), 1.0f, false, 0);
    } else {
        AudioController* pAudio = pController->m_pAudioController;
        g_pDataHandler->AddSound(pController->m_pSoundHandToHandHit2, m_pReference, 0,
            (int)((unsigned char)(pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250) * fSwing), 1.0f, false, 0);
    }
    ModFatigue(-fDamage, false);
    if (fDamage > 0.0f && IsNotKnockedDownOrOut()) {
        if ((unsigned char)GetAnimationAttachment()->m_acCurrentAnimGroup[0] < 0x13
            || (unsigned char)GetAnimationAttachment()->m_acCurrentAnimGroup[0] > 0x1A) {
            if (bAlwaysPlayHitVoice || TES3_Rand(0) % 100 < g_pWorldController->GetGameSettingValue(GMST_iVoiceHitOdds)) {
                PlayVoiceover(4);
            }
            if (m_cActorType == ACTOR_TYPE_CREATURE) {
                int iState = m_kActionData.m_ucAnimStateAttack;
                if (iState != ATTACK_STATE_SWING_UP && iState != ATTACK_STATE_SWING_DOWN
                    && iState != ATTACK_STATE_SWING_HIT && iState != ATTACK_STATE_SWING_FOLLOW_LIGHT
                    && iState != ATTACK_STATE_SWING_FOLLOW_MEDIUM && iState != ATTACK_STATE_SWING_FOLLOW_HEAVY
                    && iState != ATTACK_STATE_CASTING && iState != ATTACK_STATE_CASTING_FOLLOW
                    && iState != ATTACK_STATE_PICKING_PROBING) {
                    m_kActionData.m_ucAnimGroupStunEffect = 0x22;
                }
            } else {
                m_kActionData.m_ucAnimGroupStunEffect = 0x22;
            }
        }
    }
    return fDamage;
}

// Whether any of the spell's effects is cast on a target.
static inline bool HasTargetEffect(Spell* pSpell) {
    for (int i = 0; i < 8; i++) {
        if (pSpell->m_akEffects[i].m_cRangeType == 2 && pSpell->m_akEffects[i].m_sEffectID != -1) return true;
    }
    return false;
}

float MobileActor::GetAttackReach() {
    float fReach = 1.0f;
    int iAction = 0;
    if (m_cActorType != ACTOR_TYPE_PLAYER && m_pCombatSession) iAction = m_pCombatSession->m_iSelectedAction;
    bool bArmed = (m_pReadiedWeapon && m_pReadiedWeapon->m_pObject) || m_kCurrentSpell.m_pSpell;
    if (!bArmed && iAction != 5) {
        fReach = g_pWorldController->GetFloatGameSetting(GMST_fHandToHandReach);
        if (fReach == 0.0f) fReach = 1.0f;
        return fReach;
    }
    if (iAction == 5) {
        float fSpeed = 1.0f;
        Spell* pSpell = m_kCurrentSpell.m_pSpell;
        if (pSpell) {
            if (HasTargetEffect(pSpell)) {
                for (unsigned short j = 0; j < 8; j++) {
                    fSpeed = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pSpell->m_akEffects[j].m_sEffectID)->m_fSpeed;
                    if (fSpeed != 0.0f) break;
                }
            }
        }
        float fMaxSpeed = g_pWorldController->GetFloatGameSetting(GMST_fTargetSpellMaxSpeed);
        if (fMaxSpeed < 1000.0f) fMaxSpeed = 1000.0f;
        fReach = fMaxSpeed * fSpeed;
    } else if (m_pReadiedWeapon && m_pReadiedWeapon->m_pObject) {
        Weapon* pWeapon = (Weapon*)m_pReadiedWeapon->m_pObject;
        if (pWeapon->m_cWeaponType >= WEAPON_TYPE_BOW) {
            fReach = g_pWorldController->GetFloatGameSetting(GMST_fProjectileMaxSpeed);
            if (fReach < 1000.0f) fReach = 1000.0f;
            EquipmentStack* pAmmo = m_pReadiedAmmo;
            WeaponData* pData = pAmmo ? (WeaponData*)&((Weapon*)pAmmo->m_pObject)->m_fWeight : 0;
            if (pAmmo) fReach *= pData->m_fSpeed;
        } else {
            float fWeaponReach = pWeapon->m_fReach;
            if (fWeaponReach > 1.0f) fReach = fWeaponReach;
        }
    }
    if (fReach <= 0.0f) fReach = 1.0f;
    return fReach;
}
