// TES3::MobileActor in combat: taking damage. A file of its own: the
// original calls MobileActor functions that VC6 would inline from
// mobile_actor.cpp (RetireMagic).
#include <stdio.h>
#include <stdlib.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/item_data.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/splash_controller.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/weapon.h>
#include <game/world_controller.h>

// Dead (0x13) or dying (0x12).
static inline bool IsDeadOrDying(MobileActor* pMobile) {
    return pMobile->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD || pMobile->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DYING;
}

// A signed byte promoted before the shift keeps VC6 from folding this
// to a direct memory test. Only the low bit of the result is used.
static inline bool IsSilver(const Weapon* pWeapon) {
    signed char cFlags = pWeapon->m_ucMaterialFlags;
    return ((unsigned int)cFlags >> 1) & 1;
}

static inline void GetAttackWeapon(Weapon*& rpWeapon, MobileActor* pAttacker, MobileProjectile* pProjectile) {
    rpWeapon = 0;
    if (pProjectile) {
        rpWeapon = pProjectile->m_pFiringWeapon;
    } else if (pAttacker->m_pReadiedWeapon) {
        rpWeapon = (Weapon*)pAttacker->m_pReadiedWeapon->m_pObject;
    }
}

void MobileActor::ApplyPhysicalHit(MobileActor* pAttacker, MobileActor* pDefender, float fDamage, float fSwing, MobileProjectile* pProjectile, bool bAlwaysPlayHitVoice) {
    if (!pDefender || IsDeadOrDying(pDefender)) return;
    Weapon* pWeapon = 0;
    float fFinalDamage = fDamage;
    if (pAttacker && !IsDeadOrDying(pAttacker)) {
        GetAttackWeapon(pWeapon, pAttacker, pProjectile);
        if (pWeapon && !(pWeapon->m_ucMaterialFlags & 1) && !pWeapon->GetEnchantment()) {
            Weapon* pAmmo = pProjectile ? (Weapon*)pProjectile->m_pReference->m_pBaseObject : 0;
            if (!pProjectile || (!(pAmmo->m_ucMaterialFlags & 1) && !pAmmo->GetEnchantment())) {
                int iResist = pDefender->m_aiEffectAttributes[EFFECT_ATTRIBUTE_RESIST_NORMAL_WEAPONS];
                fFinalDamage = (1.0f - iResist * 0.01f) * fDamage;
                if (pAttacker->m_cActorType == ACTOR_TYPE_PLAYER && iResist == 100) {
                    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sMagicTargetResistsWeapons), 0, true);
                }
            }
        }
        if (fFinalDamage > 0.001f) g_pWorldController->m_pSplashController->SpawnBloodSplash(pDefender, pAttacker);
    }
    if (pDefender->GetFlagWerewolf()) {   // silver hurts a werewolf more
        if (pProjectile) {
            if (IsSilver((Weapon*)pProjectile->m_pReference->m_pBaseObject)) {
                fFinalDamage = g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSilverWeaponDamageMult) * fFinalDamage;
            }
        } else if (pWeapon && IsSilver(pWeapon)) {
            fFinalDamage = g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSilverWeaponDamageMult) * fFinalDamage;
        }
    }
    bool bHasWeapon = pWeapon || pProjectile;
    bool bPlayerAttacks = pAttacker->m_cActorType == ACTOR_TYPE_PLAYER;
    if (!IsDeadOrDying(pDefender) && fFinalDamage > 0.001f &&
        !(pDefender->m_cActorType == ACTOR_TYPE_PLAYER && (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_GOD_MODE))) {
        float fArmored = pDefender->ApplyArmorRating(fFinalDamage, fSwing, bHasWeapon);
        pDefender->HitStunTestAndReportCrime(fFinalDamage, pDefender->ApplyHealthDamage(fArmored, bPlayerAttacks, true, false));
    }
    if (bAlwaysPlayHitVoice || (fDamage > 0.001f && TES3_Rand(0) % 100 < g_pWorldController->GetGameSettingValue(GMST_iVoiceHitOdds))) {
        if (pAttacker->GetFlagWerewolf()) {
            char szSound[32];
            sprintf(szSound, "WolfHit%d", rand() % 3 + 1);
            g_pDataHandler->AddSoundById(szSound, pDefender->m_pReference, 0,
                g_pWorldController->m_pAudioController->m_ucVolumeMaster * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250, 1.0f, 0);
        } else {
            pDefender->PlayVoiceover(4);
        }
    }
    ItemData* pItemData = pDefender->GetReference()->GetAttachedItemData();
    if (pItemData && pItemData->m_pVariables && pWeapon) {
        WeaponHitFlags* pHit = pItemData->m_pVariables->FindHitFlags(pWeapon);
        if (pHit && (pHit->m_ucFlags & 4)) pHit->m_ucFlags = (pHit->m_ucFlags & ~0x20) | 0x10;
    }
    if (pAttacker && !IsDeadOrDying(pAttacker) && fDamage > 1.0f && pAttacker->m_cActorType == ACTOR_TYPE_PLAYER) {
        if (pProjectile) {
            float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_MARKSMAN)->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_MARKSMAN, fProgress);
        } else if (pWeapon) {
            int iSkill = g_aiWeaponTypeSkills[pWeapon->m_cWeaponType];
            float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(iSkill)->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(iSkill, fProgress);
        } else {
            float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_HAND_TO_HAND)->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_HAND_TO_HAND, fProgress);
        }
    }
    if ((g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_COMBAT_STATS) && pAttacker) {   // combat stats on the console
        float fScale = 0.0f;
        if (pDefender->m_cActorType == ACTOR_TYPE_PLAYER) {
            if (g_pWorldController->m_fDifficulty > 0.0f) {
                fScale = g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
            } else {
                fScale = 1.0f / g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
            }
        } else if (pAttacker->m_cActorType == ACTOR_TYPE_PLAYER) {
            if (g_pWorldController->m_fDifficulty > 0.0f) {
                fScale = -1.0f / g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
            } else {
                fScale = -(g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty);
            }
        }
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        const char* pcDefender = pDefender->m_pReference->m_pBaseObject->GetObjectID();
        const char* pcAttacker = pAttacker->m_pReference->m_pBaseObject->GetObjectID();
        sprintf(pcBuffer, "%s hit (%.0f/%.0f) %s", pcAttacker, fDamage, (fScale + 1.0f) * fFinalDamage, pcDefender);
        UI_ConsoleLogResult(pcBuffer, false);
    }
}

bool ShouldBodyFloat(MobileActor* pMobile);   // the body should float (WaterImpact) on death

// The volume of a hit sound: the effects volume, louder with a harder swing.
static inline unsigned char HitSoundVolume(float fSwingVolume) {
    unsigned char ucVolume = (unsigned char)(g_pWorldController->m_pAudioController->m_ucVolumeMaster * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250);
    return (unsigned char)(ucVolume * fSwingVolume);
}

bool MobileActor::ApplyHealthDamage(float fDamage, bool bIsPlayerAttack, bool bScaleWithDifficulty, bool bDoNotChangeHealth) {
    bool bKilled = false;
    if (m_cActorType == ACTOR_TYPE_PLAYER && (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_GOD_MODE)) return false;   // god mode
    if (!bDoNotChangeHealth) {
        if (bScaleWithDifficulty) {
            float fScale = 0.0f;
            if (m_cActorType == ACTOR_TYPE_PLAYER) {
                if (g_pWorldController->m_fDifficulty > 0.0f) {
                    fScale = g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
                } else {
                    fScale = 1.0f / g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
                }
            } else if (bIsPlayerAttack) {
                if (g_pWorldController->m_fDifficulty > 0.0f) {
                    fScale = -1.0f / g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty;
                } else {
                    fScale = -(g_pWorldController->GetFloatGameSetting(GMST_fDifficultyMult) * g_pWorldController->m_fDifficulty);
                }
            }
            fDamage = (fScale + 1.0f) * fDamage;
        }
        m_kHealth.ModCurrentWithCaps(-fDamage, true, false, false);
    }
    float fSwingVolume = m_kActionData.m_fAttackSwing * 0.02f + 0.98f;
    if (fDamage > 0.001f) {
        if (GetFlagCrittable()) {
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundCriticalDamage, m_pReference, 0, HitSoundVolume(fSwingVolume), 1.0f, false, 0);
        } else if (GetFlagBit25() && m_fHoldBreathTime < 0.0f) {   // drowning
            if (!g_pDataHandler->GetSoundPlaying(g_pWorldController->m_pSoundDrowningDamage, m_pReference)) {
                g_pDataHandler->AddSound(g_pWorldController->m_pSoundDrowningDamage, m_pReference, 0, HitSoundVolume(fSwingVolume), 1.0f, false, 0);
            }
        } else {
            if (!g_pDataHandler->GetSoundPlaying(g_pWorldController->m_pSoundHealthDamage, m_pReference)) {
                g_pDataHandler->AddSound(g_pWorldController->m_pSoundHealthDamage, m_pReference, 0, HitSoundVolume(fSwingVolume), 1.0f, false, 0);
            }
        }
    }
    if (m_cActorType == ACTOR_TYPE_PLAYER && !bIsPlayerAttack) g_pWorldController->FlashHitFader(fDamage);
    if (m_kHealth.GetCurrent() <= 1.0f) {
        if (GetFlagBit25() && m_fHoldBreathTime < 0.0f &&
            !g_pDataHandler->GetSoundPlaying(g_pWorldController->m_pSoundDrown, m_pReference)) {
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundDrown, m_pReference, 0, HitSoundVolume(fSwingVolume), 1.0f, false, 0);
        }
        if (ShouldBodyFloat(this)) WaterImpact(true);
        if (m_pActorAnimationController) m_pActorAnimationController->OnActorDeath();
        m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_DYING;   // dying
        m_kHealth.SetCurrentCapped(0.0f, true);
        SetAIPackage(0);
        PlayVoiceover(4);
        if (m_cActorType == ACTOR_TYPE_PLAYER) {
            RetireMagic();
            g_pWorldController->m_pMagicInstanceController->m_bFlagNoProcess = true;
        }
        if (m_pReference->m_pBaseObject->IsEssential()) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sKilledEssential), 0, true);
        }
        bKilled = true;
    }
    if (UI_FindMenu(g_idMenuStat) && m_cActorType == ACTOR_TYPE_PLAYER) {
        float fBase = m_kHealth.GetBase();
        float fCurrent = m_kHealth.GetCurrent();
        UI_UpdateFillBar(g_idMenuStat_health_fillbar, fCurrent, fBase);
    }
    if (m_cActorType != ACTOR_TYPE_PLAYER && bIsPlayerAttack) UpdateEnemyHealthBar(&m_kHealth);
    return bKilled;
}
