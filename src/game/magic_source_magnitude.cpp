// MagicSourceInstance: small questions about a cast.
#include <game/magic_effect.h>
#include <game/magic_effect_map.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/spell_effects.h>
#include <game/ui.h>
#include <game/world_controller.h>

void MagicSourceInstance::OnAbsorbedMagic(MobileActor* pMobile) {
    int iCost = 0;
    if (m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL) iCost = m_kSourceCombo.m_pSpell->m_usMagickaCost;
    if (m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT) iCost = m_kSourceCombo.m_pEnchantment->m_usChargeCost;
    pMobile->m_kMagicka.ModCurrentWithCaps((float)iCost, true, true, false);
    if (pMobile == g_pWorldController->GetMobilePlayer()) {
        float fBase = pMobile->m_kMagicka.GetBase();
        float fCurrent = pMobile->m_kMagicka.GetCurrent();
        UI_UpdateFillBar(g_idMenuStat_magic_fillbar, fCurrent, fBase);
    }
}

// The separate success flag keeps the empty-table return distinct from a null item.
static inline bool FindFirstItem(MagicEffectMap* pMap, MagicEffectMap::Item*& pItem) {
    for (unsigned int i = 0; i < pMap->m_uiHashSize; ++i) {
        if (pMap->m_ppkHashTable[i]) {
            pItem = pMap->m_ppkHashTable[i];
            return true;
        }
    }
    return false;
}

int MagicSourceInstance::GetMagnitudeForIndex(int iIndex) {   // 0x00518380
    int iMagnitude = 0;
    if (iIndex >= 0 && iIndex < 8) {
        MagicEffectMap* pMap = &m_aEffects[iIndex];
        MagicEffectMap::Item* pItem;
        if (FindFirstItem(pMap, pItem) && pItem) {
            const char* pcTargetID;
            MagicEffectInstance kInstance;
            GetNextItem(pMap, pItem, pcTargetID, kInstance);
            if (!(g_auiEffectFlags[GetSourceCombo()->GetSourceEffects()[iIndex].m_sEffectID] & EFFECT_FLAG_NO_MAGNITUDE)) {
                iMagnitude = kInstance.m_iMagnitude;
            }
        }
    }
    return iMagnitude;
}
