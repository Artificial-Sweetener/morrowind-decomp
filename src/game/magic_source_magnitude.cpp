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
            const char* pcTargetID;
            MagicEffectInstance kInstance;
            GetNextItem(pMap, pItem, pcTargetID, kInstance);
            if (!(g_auiEffectFlags[GetSourceCombo()->GetSourceEffects()[iIndex].m_sEffectID] & EFFECT_FLAG_NO_MAGNITUDE)) {
                return kInstance.m_iMagnitude;
            }
        }
        return 0;
    }
    return iMagnitude;
}
