// The chance shown when building the spell list. The menu rounds and clamps it.
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/world_controller.h>

// The menu has its own copy of the school-to-skill table.
extern int g_aiMenuSchoolSkills[];   // 0x007b7ff8

float UI_GetSpellChance(Spell* pSpell) {   // 0x005e1570
    // The menu picks the lowest current skill. Ties keep the first effect.
    int iLowest = 0;
    float fLowest = 5000.0f;
    int i = 0;
    Effect* pEffect = pSpell->m_akEffects;
    for (; i < 8; ++i, ++pEffect) {
        if (pEffect->m_sEffectID != -1) {
            int iEffectID = pEffect->m_sEffectID;
            int iSchool = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_iSchool;
            SkillStatistic* pSkill = g_pWorldController->GetMobilePlayer()->GetSkillStatistic(
                g_aiMenuSchoolSkills[iSchool]);
            if (pSkill->GetCurrent() < fLowest) {
                fLowest = pSkill->GetCurrent();
                iLowest = i;
            }
        }
    }

    int iEffectID = pSpell->m_akEffects[iLowest].m_sEffectID;
    int iSchool = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_iSchool;
    float fChance = g_pWorldController->GetMobilePlayer()->GetSkillStatistic(
        g_aiMenuSchoolSkills[iSchool])->GetCurrent() * 2.0f;
    fChance -= pSpell->m_usMagickaCost;
    fChance += g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent() * 0.2f;
    return fChance + g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
}
