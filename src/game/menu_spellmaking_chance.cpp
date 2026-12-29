// The success chance the spellmaking menu shows. Function names are working names.
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuSpellmaking;                   // 0x007d698c
extern UI_ID g_idMenuSpellmaking_Effect;            // 0x007d698e
extern UI_ID g_idMenuSpellmaking_Scroll;            // 0x007d689c
extern UI_ID g_idMenuSpellmaking_SpellChance;       // 0x007d69c4
extern UI_ID g_idMenuSpellmaking_SpellPointCost;    // 0x007d6944
extern int g_aiSpellmakingSchoolSkills[];           // 0x007bac2c: the skill of each magic school; working name

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline SkillStatistic* GetSchoolSkill(int iSchool) {
    return g_pWorldController->GetMobilePlayer()->GetSkillStatistic(g_aiSpellmakingSchoolSkills[iSchool]);
}

// The caller passes three zeros, which are not used.
void UI_UpdateSpellmakingChance(int iA, int iB, int iC) {   // 0x006224e0
    Element* pMenu = UI_FindMenu(g_idMenuSpellmaking);
    float fLowest = 5000.0f;
    Element* pCost = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellPointCost);
    PropertyKey kValue;
    kValue.m_id = g_idMenuSpellmaking_Effect;
    int iCost = (int)pCost->GetProperty(kValue, 2, 0, 0).m_fFloat;
    Element* pChance = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellChance);
    Element* pHardest = 0;
    Element* pPane = WidgetScrollPane_GetContentPane(
        GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_Scroll));
    if (!pPane) return;
    int iCount = pPane->m_vChildren.size();
    if (!iCount) return;
    // The effect whose school the player is worst at decides.
    for (int i = 0; i < iCount; i++) {
        Element* pRow = pPane->m_vChildren[i];
        PropertyKey kEffect;
        kEffect.m_id = g_idMenuSpellmaking_Effect;
        MagicEffect* pEffect = (MagicEffect*)pRow->GetProperty(kEffect, 8, 0, 0).m_pPointer;
        if (pEffect->m_iID != -1) {
            SkillStatistic* pSkill = GetSchoolSkill(pEffect->m_iSchool);
            if (pSkill->GetCurrent() < fLowest) {
                fLowest = pSkill->GetCurrent();
                pHardest = pRow;
            }
        }
    }
    float fChance = 0.0f;
    if (!pHardest) return;
    PropertyKey kEffect;
    kEffect.m_id = g_idMenuSpellmaking_Effect;
    MagicEffect* pEffect = (MagicEffect*)pHardest->GetProperty(kEffect, 8, 0, 0).m_pPointer;
    if (pEffect) {
        SkillStatistic* pSkill = GetSchoolSkill(pEffect->m_iSchool);
        g_pWorldController->GetMobilePlayer();   // the result is not used
        fChance = pSkill->GetCurrent() * 2.0f;
        fChance -= iCost;
        fChance += g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent() * 0.2f;
        fChance += g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    }
    pChance->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Effect, ValueOf(fChance), 2);
}
