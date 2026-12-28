// MobileActor::RestHour: what an hour of resting or waiting gives back.
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

// Health regained in an hour for each point of endurance.
#define REST_HEALTH_MULT 0.1f

#define SECONDS_PER_HOUR 3600.0f

// The original also has these out of line, at 0x0050fbb0 to 0x0050fbf0.
static inline void UpdateHealthBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_health_fillbar, fCurrent, fBase); }
static inline void UpdateMagickaBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_magic_fillbar, fCurrent, fBase); }
static inline void UpdateFatigueBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_fatigue_fillbar, fCurrent, fBase); }

void MobileActor::RestHour(bool bWaiting) {   // 0x0052b610
    if (!bWaiting) {
        float fEndurance = m_akAttributes[ATTRIBUTE_ENDURANCE].GetCurrent();
        float fHealth = m_kHealth.GetCurrent();
        if (m_kHealth.GetBase() > fHealth && fHealth > 0.0f) {
            if (m_kHealth.GetBase() > fHealth) fHealth += fEndurance * REST_HEALTH_MULT;
            if (m_kHealth.GetBase() >= fHealth) m_kHealth.ModCurrentWithCaps(fEndurance * REST_HEALTH_MULT, true, false, false);
            else m_kHealth.SetCurrentCapped(m_kHealth.GetBase(), true);
        }
        if (!GetActorBit(MOBILE_BIT_STUNTED_MAGICKA)) {
            float fIntelligence = m_akAttributes[ATTRIBUTE_INTELLIGENCE].GetCurrent();
            float fMagicka = m_kMagicka.GetCurrent();
            if (m_kMagicka.GetBase() > fMagicka) {
                if (m_kMagicka.GetBase() > fMagicka) fMagicka += g_pWorldController->GetFloatGameSetting(GMST_fRestMagicMult) * fIntelligence;
                if (m_kMagicka.GetBase() >= fMagicka) {
                    m_kMagicka.ModCurrentWithCaps(g_pWorldController->GetFloatGameSetting(GMST_fRestMagicMult) * fIntelligence, true, false, false);
                } else {
                    m_kMagicka.SetCurrentCapped(m_kMagicka.GetBase(), true);
                }
            }
        }
    }

    float fFatigue = m_kFatigue.GetCurrent();
    if (m_kFatigue.GetBase() > fFatigue) {
        float fReturn = g_pWorldController->GetFloatGameSetting(GMST_fFatigueReturnBase);
        float fEmpty = 1.0f - m_kEncumbrance.GetNormalized();
        fReturn += g_pWorldController->GetFloatGameSetting(GMST_fFatigueReturnMult) * fEmpty;
        fReturn = m_akAttributes[ATTRIBUTE_ENDURANCE].GetCurrent() * fReturn;
        fReturn = g_pWorldController->GetFloatGameSetting(GMST_fEndFatigueMult) * fReturn * SECONDS_PER_HOUR;
        float fNew = m_kFatigue.GetCurrent() + fReturn;
        if (m_kFatigue.GetBase() >= fNew) m_kFatigue.ModCurrentWithCaps(fReturn, false, false, false);
        else m_kFatigue.SetCurrentToBase();
    }

    if (this == g_pWorldController->GetMobilePlayer() && UI_FindMenu(g_idMenuStat)) {
        UpdateHealthBar(m_kHealth.GetCurrent(), m_kHealth.GetBase());
        UpdateFatigueBar(m_kFatigue.GetCurrent(), m_kFatigue.GetBase());
        if (!GetActorBit(MOBILE_BIT_STUNTED_MAGICKA)) UpdateMagickaBar(m_kMagicka.GetCurrent(), m_kMagicka.GetBase());
    }
}
