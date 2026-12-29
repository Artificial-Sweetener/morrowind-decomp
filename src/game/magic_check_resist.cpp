// CheckResist: how much of a magic effect its target resists.
#include <stdio.h>
#include <stdlib.h>
#include <game/alchemy.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/spell_effects.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_PrintConsoleLine(const char* pcText, bool bDefaultColour);   // 0x005b2c20

#define SHOWS_MAGIC_STATS() (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_MAGIC_STATS)

// Willpower and Luck against the caster's chance to cast the spell, plus the
// target's resistance to the effect. The result goes to m_fResistedPercent.
void CheckResist(MagicSourceInstance* pSource, MagicEffectInstance* pInstance, int iEffectIndex, int iResistAttribute) {   // 0x00517e40
    if (iResistAttribute == NO_RESIST_ATTRIBUTE || pSource->m_bBypassResistances) {
        pInstance->m_fResistedPercent = 0.0f;
        return;
    }
    if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL && pSource->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_ABILITY) {
        pInstance->m_fResistedPercent = 0.0f;
        return;
    }
    MobileActor* pTarget = (MobileActor*)pInstance->m_pTarget->GetAttachedMobileObject();
    if (!pTarget) return;
    if (pTarget != g_pWorldController->GetMobilePlayer()
        && ((pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL && pSource->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_DISEASE)
            || pSource->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_BLIGHT)) {
        pInstance->m_fResistedPercent = 0.0f;
        return;
    }
    Effect* pEffects = pSource->m_kSourceCombo.GetSourceEffects();
    int iResistance = 0;
    if (iResistAttribute >= 0 && iResistAttribute < NO_RESIST_ATTRIBUTE) iResistance = pTarget->m_aiEffectAttributes[iResistAttribute];
    float fCastChance = 100.0f;
    if (pSource->m_pCaster && pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL) {
        fCastChance = pSource->m_kSourceCombo.m_pSpell->CalculateCastChance((MobileActor*)pSource->m_pCaster->GetAttachedMobileObject(), true, 0);
    }
    if (SHOWS_MAGIC_STATS()) {
        if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL) {
            Spell* pSpell = pSource->m_kSourceCombo.m_pSpell;
            char* pcText = g_kThreadSafeStringBuffer.Get();
            sprintf(pcText, "CheckResist: Spell %s", pSpell->GetObjectID());
        } else if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT) {
            Enchantment* pEnchantment = pSource->m_kSourceCombo.m_pEnchantment;
            char* pcText = g_kThreadSafeStringBuffer.Get();
            sprintf(pcText, "CheckResist: Enchanting %s", pEnchantment->GetObjectID());
        } else if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY) {
            Alchemy* pAlchemy = pSource->m_kSourceCombo.m_pAlchemy;
            char* pcText = g_kThreadSafeStringBuffer.Get();
            sprintf(pcText, "CheckResist: Alchemy %s", pAlchemy->GetObjectID());
        }
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
        const char* pcCaster = pSource->m_pCaster ? pSource->m_pCaster->GetObjectID() : "(OBJECT)";
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, "           : Caster %s; Target %s", pcCaster, pInstance->m_pTarget->GetObjectID());
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
        char* pcTargetText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcTargetText, "           : Target Willpower: %f Luck: %f FatigueMult: %f EffectResist: %d",
            pTarget->m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent(), pTarget->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent(),
            pTarget->GetFatigueTerm(), iResistance);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
        char* pcCastText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcCastText, "           : Casting Chance: %f, Override: %f", fCastChance, pSource->m_fOverrideCastChance);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
    }
    pInstance->m_fResistedPercent = 0.0f;
    pInstance->m_fResistedPercent += pTarget->m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent();
    pInstance->m_fResistedPercent += pTarget->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    pInstance->m_fResistedPercent *= pTarget->GetFatigueTerm();
    if (SHOWS_MAGIC_STATS()) {
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, "           : Save Chance: %f", pInstance->m_fResistedPercent);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
    }
    if (fCastChance != 0.0f) pInstance->m_fResistedPercent = pInstance->m_fResistedPercent / fCastChance * 50.0f;
    float fRoll = rand() * (100.0f / RAND_MAX);
    Effect* pEffect = &pEffects[iEffectIndex];
    // An effect without a magnitude is resisted whole or not at all.
    if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_NO_MAGNITUDE) fRoll -= iResistance;
    if (SHOWS_MAGIC_STATS()) {
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, "           : Need to Beat: %f, Roll: %f", pInstance->m_fResistedPercent, fRoll);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
    }
    if (pInstance->m_fResistedPercent > fRoll) {
        if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_NO_MAGNITUDE) pInstance->m_fResistedPercent = 100.0f;
        else if (pInstance->m_fResistedPercent < 100.0f) pInstance->m_fResistedPercent = fRoll / pInstance->m_fResistedPercent;
        else pInstance->m_fResistedPercent = fRoll * 0.01f;
    } else {
        pInstance->m_fResistedPercent = 0.0f;
    }
    if (SHOWS_MAGIC_STATS()) {
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, "           : Resist Result: %f", pInstance->m_fResistedPercent);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
    }
    pInstance->m_fResistedPercent += iResistance;
    pInstance->m_fResistedPercent = pInstance->m_fResistedPercent < 100.0f ? pInstance->m_fResistedPercent : 100.0f;
    if (SHOWS_MAGIC_STATS()) {
        char* pcText = g_kThreadSafeStringBuffer.Get();
        sprintf(pcText, "           : Final Resist: %f (effect resistance added and clamped)", pInstance->m_fResistedPercent);
        UI_PrintConsoleLine(g_kThreadSafeStringBuffer.Get(), false);
    }
}
