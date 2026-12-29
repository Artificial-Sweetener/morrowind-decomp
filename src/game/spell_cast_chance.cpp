// TES3::Spell: how likely an actor is to cast it.
#include <float.h>
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/power_map.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern int g_aiSchoolSkills[];   // 0x007926b8: the skill of each magic school

static inline bool AlwaysSucceeds(Spell* pSpell) { return (pSpell->m_usSpellFlags >> 2) & 1; }

// Abilities, diseases and curses always work, and so does a power that was not
// used lately. For a spell the skill that counts is the one furthest below the
// cost of its effect.
float Spell::CalculateCastChance(MobileActor* pCaster, bool bCheckMagicka, int* piSchool) {   // 0x004aa950
    float fChance = 100.0f;
    int iSchool = NO_MAGIC_SCHOOL;
    int iSkill = -1;
    float fCost = m_usMagickaCost;
    float fLowestMargin = FLT_MAX;
    if (piSchool) *piSchool = iSchool;
    if (pCaster) {
        if (pCaster->m_aiEffectAttributes[EFFECT_ATTRIBUTE_SILENCE]) return 0.0f;
        if (bCheckMagicka && pCaster->m_kMagicka.GetCurrent() < fCost) return 0.0f;
        if (m_cCastType != SPELL_CAST_SPELL && m_cCastType != SPELL_CAST_POWER) return 100.0f;
        if (m_cCastType == SPELL_CAST_POWER) {
            double dLastUsed;
            if (GetPowers(pCaster)->GetAt(this, dLastUsed)) return 0.0f;
        } else if (!AlwaysSucceeds(this)) {
            for (int i = 0; i < 8; i++) {
                int iEffectID = m_akEffects[i].m_sEffectID;
                if (iEffectID == -1) continue;
                float fEffectCost = Effect::CalculateCost(&m_akEffects[i]);
                int iEffectSchool = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_iSchool;
                float fMargin = 2.0f * pCaster->GetSkillValue(g_aiSchoolSkills[iEffectSchool]) - fEffectCost;
                if (fMargin < fLowestMargin) {
                    fLowestMargin = fMargin;
                    iSchool = iEffectSchool;
                    iSkill = (int)pCaster->GetSkillValue(g_aiSchoolSkills[iEffectSchool]);
                } else if (iSchool == NO_MAGIC_SCHOOL) {
                    iSchool = iEffectSchool;
                }
            }
            if (iSkill != -1) fChance = 2.0f * iSkill;

            int iSound = pCaster->m_aiEffectAttributes[EFFECT_ATTRIBUTE_SOUND];
            fChance = pCaster->m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent() * 0.2f + (fChance - fCost + iSound);
            fChance += pCaster->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
            fChance *= pCaster->GetFatigueTerm();
            if (piSchool) *piSchool = iSchool;
            if (pCaster->m_cActorType != ACTOR_TYPE_PLAYER
                || !(g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_GOD_MODE)) return fChance;
        }
    }
    return 100.0f;
}

// The same for an NPC whose spells are being chosen: fatigue does not count, and
// the skill is that of one school. With NO_MAGIC_SCHOOL it is again the one
// furthest below the cost of its effect.
float Spell::CalculateCastChanceForNPC(NPC* pNPC, int iSchool) {   // 0x004aac00
    float fChance = 100.0f;
    float fLowestMargin = FLT_MAX;
    int iSkill = -1;
    unsigned char* pucSkills = pNPC->m_aucSkills;
    if (m_cCastType != SPELL_CAST_SPELL) return 100.0f;
    if (AlwaysSucceeds(this)) return 100.0f;
    if (iSchool != NO_MAGIC_SCHOOL) {
        iSkill = pucSkills[g_aiSchoolSkills[iSchool]];
    } else {
        for (int i = 0; i < 8; i++) {
            int iEffectID = m_akEffects[i].m_sEffectID;
            if (iEffectID == -1) continue;
            float fEffectCost = Effect::CalculateCost(&m_akEffects[i]);
            int iEffectSchool = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_iSchool;
            int iEffectSkill = pucSkills[g_aiSchoolSkills[iEffectSchool]];
            float fMargin = 2.0f * iEffectSkill - fEffectCost;
            if (fMargin < fLowestMargin) {
                fLowestMargin = fMargin;
                iSkill = iEffectSkill;
            }
        }
    }
    float fCost = m_usMagickaCost;
    if (iSkill != -1) fChance = 2.0f * iSkill;
    fChance = fChance - fCost + pNPC->m_aucAttributes[ATTRIBUTE_WILLPOWER] * 0.2f;
    fChance += pNPC->m_aucAttributes[ATTRIBUTE_LUCK] * 0.1f;
    return fChance;
}
