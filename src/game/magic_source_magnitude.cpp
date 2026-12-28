// MagicSourceInstance: small questions about a cast.
#include <game/magic_effect.h>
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

// NiTMapBase's GetFirstPos: the first item in the table.
static inline MagicEffectMap::Item* GetFirstItem(MagicEffectMap* pMap) {
    for (unsigned int i = 0; i < pMap->m_uiHashSize; i++) {
        if (pMap->m_ppkHashTable[i]) return pMap->m_ppkHashTable[i];
    }
    return 0;
}

// NiTMapBase's GetNext: copies the item's value and steps to the next item.
static inline void GetNextItem(MagicEffectMap* pMap, MagicEffectMap::Item*& pItem, MagicEffectInstance& kValue) {
    kValue = pItem->m_val;
    if (pItem->m_pkNext) {
        pItem = pItem->m_pkNext;
        return;
    }
    for (unsigned int i = pMap->KeyToHashIndex(pItem->m_key) + 1; i < pMap->m_uiHashSize; i++) {
        if (pMap->m_ppkHashTable[i]) {
            pItem = pMap->m_ppkHashTable[i];
            return;
        }
    }
    pItem = 0;
}

// NOT MATCHING YET (0x00518380): 184 bytes against 208. Everything from the
// first-item scan to the flag test matches. The original returns a zeroed
// edx variable (its own epilogue) for an index out of range and for an empty
// table, and a literal 0 when the scan finds nothing or the effect has no
// magnitude; ours sends all four to one return 0. Tried: early returns, the
// result variable around the in-range block, a while loop over the item, and
// the first-item helper with a break instead of returns.
int MagicSourceInstance::GetMagnitudeForIndex(int iIndex) {
    int iMagnitude = 0;
    if (iIndex >= 0 && iIndex < 8) {
        MagicEffectMap* pMap = &m_aEffects[iIndex];
        MagicEffectMap::Item* pItem = GetFirstItem(pMap);
        if (pItem) {
            MagicEffectInstance kInstance;
            GetNextItem(pMap, pItem, kInstance);
            if (!(g_auiEffectFlags[GetSourceCombo()->GetSourceEffects()[iIndex].m_sEffectID] & EFFECT_FLAG_NO_MAGNITUDE)) {
                return kInstance.m_iMagnitude;
            }
        }
        return 0;
    }
    return iMagnitude;
}
