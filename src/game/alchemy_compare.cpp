// Compares two potions. Working names.
#include <game/alchemy.h>
#include <game/magic_effect.h>

// Whether the other potion has the same value, weight and effects. The effects may be in
// another order. Two potions without effects are not the same.
bool Alchemy::IsSamePotion(Alchemy* pOther) {   // 0x004ac1a0
    bool bSame = true;
    int iEffects = 0;
    if (m_usValue == pOther->m_usValue && m_fWeight == pOther->m_fWeight) {
        for (int i = 0; i < 8 && bSame; i++) {
            Effect kOther = pOther->m_akEffects[i];
            if (kOther.m_sEffectID != -1) {
                iEffects++;
                for (int j = 0; j < 8; j++) {
                    Effect kEffect = m_akEffects[j];
                    if (kEffect.m_sEffectID == kOther.m_sEffectID && kEffect.m_iDuration == kOther.m_iDuration
                        && kEffect.m_iMagnitudeMax == kOther.m_iMagnitudeMax) {
                        if (g_auiEffectFlags[kOther.m_sEffectID] & EFFECT_FLAG_TARGET_SKILL) {
                            bSame = pOther->m_akEffects[i].m_cSkillID == m_akEffects[j].m_cSkillID;
                        } else if (g_auiEffectFlags[kOther.m_sEffectID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                            if (pOther->m_akEffects[i].m_cAttributeID == m_akEffects[j].m_cAttributeID) {
                                bSame = true;
                                break;
                            }
                            bSame = false;
                        } else {
                            bSame = true;
                            break;
                        }
                    } else {
                        bSame = false;
                    }
                }
            }
        }
        if (iEffects) return bSame;
    }
    return false;
}
