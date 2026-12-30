// MobileNPC: armor rating and the effect of a hit on the piece it strikes.
#include <game/actor.h>
#include <game/armor.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/skill.h>
#include <game/util.h>
#include <game/world_controller.h>

enum { GMST_fCombatArmorMinMult = 0x45A };

// Worn armor contributes in proportion to its remaining condition.
static inline float WornRating(MobileNPC* pNPC, EquipmentStack* pStack, float fWeight) {
    return ((Armor*)pStack->m_pObject)->CalculateArmorRating(pNPC) * pStack->m_pItemData->m_iCondition /
           ((Armor*)pStack->m_pObject)->GetDurability() * fWeight;
}

float MobileNPC::CalculateArmorRating(int* piArmorCount) {   // 0x0054d3b0
    int iCount = 0;
    float fUnarmored = GetSkillStatistic(SKILL_UNARMORED)->GetCurrent();
    fUnarmored = (g_pDataHandler->GetGameSetting(GMST_fUnarmoredBase2)->m_fValue * fUnarmored)
        * (g_pDataHandler->GetGameSetting(GMST_fUnarmoredBase1)->m_fValue * fUnarmored);
    float fRating;
    EquipmentStack* pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_CUIRASS);
    if (pStack) {
        fRating = WornRating(this, pStack, 0.3f);
        ++iCount;
    } else {
        fRating = fUnarmored * 0.3f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_PAULDRON);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_PAULDRON);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_GREAVES);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_HELMET);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_BOOTS);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.1f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.1f;
    }

    // A gauntlet takes precedence over the bracer on the same arm.
    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_GAUNTLET);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.05f);
        ++iCount;
    } else if ((pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_BRACER)) != 0) {
        fRating += WornRating(this, pStack, 0.05f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.05f;
    }

    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_GAUNTLET);
    if (pStack) {
        fRating += WornRating(this, pStack, 0.05f);
        ++iCount;
    } else if ((pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_BRACER)) != 0) {
        fRating += WornRating(this, pStack, 0.05f);
        ++iCount;
    } else {
        fRating += fUnarmored * 0.05f;
    }

    if (piArmorCount) *piArmorCount = iCount;
    return fRating + m_aiEffectAttributes[EFFECT_ATTRIBUTE_SHIELD];
}

float MobileNPC::ApplyArmorRating(float fDamage, float fSwing, bool bDamageEquipment) {   // 0x0054d820
    if (IsDyingOrDeadAnim() || fDamage <= 0.001f) return 0.0f;
    float fResult = fDamage;
    int iCount = 0;
    float fRating = CalculateArmorRating(&iCount);
    int iClass = -1;
    if (iCount) {
        fResult = fDamage / (fRating + fDamage) * fDamage;
        float fFraction = fResult / fDamage;
        if (fFraction < g_pWorldController->GetFloatGameSetting(GMST_fCombatArmorMinMult)) {
            fResult = g_pWorldController->GetFloatGameSetting(GMST_fCombatArmorMinMult) * fDamage;
        }
        fDamage -= fResult;
        if (fResult < 1.0f) fResult = 1.0f;
        unsigned char ucVolume;
        if (fDamage * 0.5f < fResult) {
            AudioController* pAudio = g_pWorldController->m_pAudioController;
            unsigned char ucEffects = pAudio->m_ucVolumeMaster * pAudio->m_ucVolumeEffects / 250;
            ucVolume = ucEffects * ((unsigned char)(fSwing * 50.0f) + 200) / 250;
        } else {
            ucVolume = 250;
        }

        int iRoll = TES3_Rand(0) % 100;
        EquipmentStack* pStack;
        if (iRoll < 30) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_CUIRASS);
        else if (iRoll < 40) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
        else if (iRoll < 50) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_PAULDRON);
        else if (iRoll < 60) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_PAULDRON);
        else if (iRoll < 70) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_GREAVES);
        else if (iRoll < 80) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_HELMET);
        else if (iRoll < 90) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_BOOTS);
        else if (iRoll < 95) {
            // A gauntlet takes precedence over the bracer on the same arm.
    pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_GAUNTLET);
            if (!pStack) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_LEFT_BRACER);
        } else {
            pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_GAUNTLET);
            if (!pStack) pStack = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_RIGHT_BRACER);
        }

        if (pStack) {
            iClass = ((Armor*)pStack->m_pObject)->GetWeightClass();
            if (bDamageEquipment) {
                pStack->m_pItemData->m_iCondition -= (int)fDamage;
                if (pStack->m_pItemData->m_iCondition <= 0) {
                    pStack->m_pItemData->m_iCondition = 0;
                    m_pNPCInstance->UnequipItem(pStack->m_pObject, true, this, true, 0);
                }
            }
        }
        switch (iClass) {
        case 2:
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundHeavyArmorHit, m_pReference, 0, ucVolume, 1.0f, false, 0);
            break;
        case 1:
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundMediumArmorHit, m_pReference, 0, ucVolume, 1.0f, false, 0);
            break;
        case 0:
            g_pDataHandler->AddSound(g_pWorldController->m_pSoundLightArmorHit, m_pReference, 0, ucVolume, 1.0f, false, 0);
            break;
        }
    }
    if (m_cActorType == ACTOR_TYPE_PLAYER) {
        if (iClass != -1) {
            int iSkill = SKILL_LIGHT_ARMOR;
            if (iClass == 1) iSkill = SKILL_MEDIUM_ARMOR;
            else if (iClass == 2) iSkill = SKILL_HEAVY_ARMOR;
            float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(iSkill)->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(iSkill, fProgress);
        } else {
            float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_UNARMORED)->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_UNARMORED, fProgress);
        }
    }
    return fResult;
}
