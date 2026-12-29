// MagicInstanceController: taking in a cast, whether new or from a saved game. Both
// functions enter it in the controller's three maps and put its effects on the
// lists of the actors they are at work on.
#include <list>
#include <game/magic_instance.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/magic_effect.h>
#include <game/magic_effect_map.h>
#include <game/mobile.h>
#include <game/power_map.h>
#include <game/reference.h>
#include <game/spell_effects.h>
#include <game/ui.h>
#include <game/world_controller.h>

typedef std::list<ActiveMagicEffect> StdEffectList;

void MagicInstanceController::AddInstance(MagicSourceInstance* pSource) {   // 0x004546c0
    if (!pSource) return;
    m_mapSerialToInstance.insert(std::make_pair(pSource->m_uiSerialNumber, pSource));
    if (pSource->m_pCaster) m_mapReferenceToSerial.insert(std::make_pair(pSource->m_pCaster, pSource->m_uiSerialNumber));
    EquipmentStack* pStack = &pSource->m_kCastingItem;
    if (pStack) m_mapItemDataToSerial.insert(std::make_pair(pStack->m_pItemData, pSource->m_uiSerialNumber));

    MagicEffectMap* pEffects = pSource->m_aEffects;
    if (pEffects) {
        for (int i = 0; i < 8; i++) {
            MagicEffectMap* pMap = &pEffects[i];
            MagicEffectMap::Item* pItem = GetFirstItem(&pEffects[i]);
            while (pItem) {
                const char* pcTargetID;
                MagicEffectInstance kInstance;
                GetNextItem(pMap, pItem, pcTargetID, kInstance);
                MobileActor* pTarget = (MobileActor*)kInstance.m_pTarget->GetAttachedMobileObject();
                if (pTarget) {
                    ActiveMagicEffect kActive(pSource->m_uiSerialNumber);
                    kActive.m_ucMagicInstanceEffectIndex = i;
                    kActive.m_bIsHarmful = (g_auiEffectFlags[pSource->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID] & EFFECT_FLAG_HARMFUL) != 0;
                    kActive.m_usDuration = pSource->m_kSourceCombo.GetSourceEffects()[i].m_iDuration;
                    kActive.m_usUnresistedMagnitude = pSource->m_kSourceCombo.GetSourceEffects()[i].m_iMagnitudeMin;
                    if (pSource->m_kSourceCombo.GetSourceEffects()[i].m_cAttributeID == -1) {
                        kActive.m_cSkillOrAttributeID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_cSkillID;
                    } else {
                        kActive.m_cSkillOrAttributeID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_cAttributeID;
                    }
                    kActive.m_sMagicEffectID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID;
                    StdEffectList& rkActiveEffects = (StdEffectList&)pTarget->m_kActiveMagicEffects;
                    rkActiveEffects.insert(rkActiveEffects.end(), kActive);
                }
            }
        }
    }
}

// A power that is in use up to its next recharge cannot be cast again; the player
// is told so.
unsigned int MagicInstanceController::ActivateSpell(Reference* pCaster, EquipmentStack* pStack, MagicSourceCombo* pCombo) {   // 0x00454a60
    MobileActor* pMobile = 0;
    if (pCaster) pMobile = (MobileActor*)pCaster->GetAttachedMobileObject();
    if (!pCombo || !pCombo->m_pGeneric) return 0;
    if (pMobile && pMobile->IsActor() && pCombo->m_ucSourceType == MAGIC_SOURCE_SPELL
        && pCombo->m_pSpell->m_cCastType == SPELL_CAST_POWER) {
        double dLastUsed;
        if (GetPowers(pMobile)->GetAt(pCombo->m_pSpell, dLastUsed)) {
            if (pMobile->m_cActorType == ACTOR_TYPE_PLAYER) {
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sPowerAlreadyUsed), 0, true);
            }
            return 0;
        }
    }
    if (pCombo->m_ucSourceType != MAGIC_SOURCE_SPELL) {
        if (!pStack || !pStack->m_pObject) {
            ReportWarning("Attempting to activate alchemy/enchantment with no source item!");
        }
        if (!pStack || !pStack->m_pObject) return 0;
    }

    MagicSourceInstance* pSource = new MagicSourceInstance(pCaster, pStack, pCombo);
    m_mapSerialToInstance.insert(std::make_pair(pSource->m_uiSerialNumber, pSource));
    if (pCaster) m_mapReferenceToSerial.insert(std::make_pair(pCaster, pSource->m_uiSerialNumber));
    if (pStack) m_mapItemDataToSerial.insert(std::make_pair(pStack->m_pItemData, pSource->m_uiSerialNumber));

    MagicEffectMap* pEffects = pSource->m_aEffects;
    if (pEffects) {
        for (int i = 0; i < 8; i++) {
            MagicEffectMap* pMap = &pEffects[i];
            MagicEffectMap::Item* pItem = GetFirstItem(&pEffects[i]);
            while (pItem) {
                const char* pcTargetID;
                MagicEffectInstance kInstance;
                GetNextItem(pMap, pItem, pcTargetID, kInstance);
                MobileActor* pTarget = (MobileActor*)kInstance.m_pTarget->GetAttachedMobileObject();
                if (pTarget) {
                    ActiveMagicEffect kActive(pSource->m_uiSerialNumber);
                    kActive.m_ucMagicInstanceEffectIndex = i;
                    kActive.m_bIsHarmful = (g_auiEffectFlags[pSource->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID] & EFFECT_FLAG_HARMFUL) != 0;
                    kActive.m_usDuration = pSource->m_kSourceCombo.GetSourceEffects()[i].m_iDuration;
                    kActive.m_usUnresistedMagnitude = pSource->m_kSourceCombo.GetSourceEffects()[i].m_iMagnitudeMin;
                    if (pSource->m_kSourceCombo.GetSourceEffects()[i].m_cAttributeID == -1) {
                        kActive.m_cSkillOrAttributeID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_cSkillID;
                    } else {
                        kActive.m_cSkillOrAttributeID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_cAttributeID;
                    }
                    kActive.m_sMagicEffectID = pSource->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID;
                    StdEffectList& rkActiveEffects = (StdEffectList&)pTarget->m_kActiveMagicEffects;
                    rkActiveEffects.insert(rkActiveEffects.end(), kActive);
                }
            }
        }
    }
    return pSource->m_uiSerialNumber;
}
