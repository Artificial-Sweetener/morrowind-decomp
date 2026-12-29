// Adding a clicked magic effect to the enchantment or the spell being made.
// Function names are working names.
#include <game/magic_effect.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment;                   // 0x007d36bc
extern UI_ID g_idMenuEnchantment_Effect;            // 0x007d36ba
extern UI_ID g_idMenuEnchantment_Start;             // 0x007d35b6
extern UI_ID g_idMenuEnchantment_Value;             // 0x007d3668
extern UI_ID g_idMenuEnchantment_scroll;            // 0x007d358e
extern UI_ID g_idMenuSpellmaking;                   // 0x007d698c
extern UI_ID g_idMenuSpellmaking_Effect;            // 0x007d698e
extern UI_ID g_idMenuSpellmaking_Start;             // 0x007d6894
extern UI_ID g_idMenuSpellmaking_Value;             // 0x007d694c
extern UI_ID g_idMenuSpellmaking_Scroll;            // 0x007d689c

bool UI_EnchantmentForward(Element* pElement);      // 0x005c3250
bool UI_PickSpellEffect(Element* pSource);          // 0x00621bb0
void UI_ShowSkillServiceList(Element* pActorElement);   // 0x0061e9c0
void UI_OpenAttributesList(Element* pBrick);        // 0x005a04d0
bool UI_EnchantHasEffect(MagicEffect* pEffect, int iSkill, int iAttribute);
bool UI_SpellmakingHasEffect(MagicEffect* pEffect, int iSkill, int iAttribute);

// A new effect needs a free place among the eight.
const unsigned int MAX_OTHER_EFFECTS = 7;

// Reads the key as one int, the way 0x005c69d0 needs it.
static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

bool __cdecl UI_EnchantEffectClick(Element* pElement, int iA, int iB, int iC, Element* pSource) {   // 0x005c2e50
    if (pElement) {
        Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
        if (!pMenu) return true;
        PropertyKey kEffect;
        kEffect.m_id = g_idMenuEnchantment_Effect;
        MagicEffect* pEffect = (MagicEffect*)pElement->GetProperty(kEffect, 8, 0, 0).m_pPointer;
        if (UI_EnchantHasEffect(pEffect, -1, -1)) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x1E6), 0, true);
            pMenu->PerformLayout(1);
            return true;
        }
        PropertyKey kScroll;
        kScroll.m_id = g_idMenuEnchantment_scroll;
        Element* pScroll = (Element*)pMenu->GetProperty(kScroll, 8, 0, 0).m_pPointer;
        Element* pList = WidgetScrollPane_GetContentPane(pScroll);
        if (pList->m_vChildren.size() > MAX_OTHER_EFFECTS) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x219), 0, true);
            pMenu->PerformLayout(1);
            return true;
        }
        pMenu->TimingUpdate();
        Element* pRow = pList->CreateBlock(UI_PROPERTY_NULL, false);
        pRow->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
        pRow->m_fWidthProportional = 1.0f;
        pRow->SetAutoWidth(true);
        pRow->SetAutoHeight(true);
        pRow->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(5), 1);
        pRow->SetProperty(UI_PROPERTY_BORDER_BOTTOM, ValueOf(10), 1);
        pRow->SetProperty(UI_PROPERTY_CLICK, (int)UI_EnchantmentForward, 0x20);
        pRow->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, (int)pEffect, 8);
        pRow->SetProperty(UI_PROPERTY_IS_PART, ValueOf(UI_PROPERTY_NULL), 0x10);
        if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_TARGET_SKILL) {
            UI_ShowSkillServiceList(pRow);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Start, ValueOf(0), 1);
        } else if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
            UI_OpenAttributesList(pRow);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Start, ValueOf(0), 1);
        } else {
            UI_ShowSetValuesMenu(pEffect, pRow, -1, -1, 0);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Start, ValueOf(0), 1);
        }
        pMenu->PerformLayout(1);
    }
    return true;
}

bool UI_EnchantHasEffect(MagicEffect* pEffect, int iSkill, int iAttribute) {   // 0x005c69d0
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (pMenu) {
        PropertyKey kScroll;
        kScroll.m_id = g_idMenuEnchantment_scroll;
        Element* pList = WidgetScrollPane_GetContentPane(GetElementProperty(pMenu, kScroll));
        if (pList) {
            int iCount = pList->m_vChildren.size();
            int iFound = 0;
            for (int i = 0; i < iCount; i++) {
                Element* pRow = pList->m_vChildren[i];
                PropertyKey kEffect;
                kEffect.m_id = g_idMenuEnchantment_Effect;
                MagicEffect* pOther = (MagicEffect*)pRow->GetProperty(kEffect, 8, 0, 0).m_pPointer;
                if (pEffect == pOther) {
                    if (g_auiEffectFlags[pOther->m_iID] & EFFECT_FLAG_TARGET_SKILL) {
                        PropertyKey kValue = *(PropertyKey*)&g_idMenuEnchantment_Value;
                        if (iSkill == pRow->GetProperty(kValue, 1, 0, 0).m_iInteger) iFound++;
                    } else if (g_auiEffectFlags[pOther->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                        PropertyKey kValue = *(PropertyKey*)&g_idMenuEnchantment_Value;
                        if (iAttribute == pRow->GetProperty(kValue, 1, 0, 0).m_iInteger) iFound++;
                    } else {
                        return true;
                    }
                }
                if (iFound > 1) return true;
            }
        }
    }
    return false;
}

bool __cdecl UI_SpellmakingEffectClick(Element* pElement, int iA, int iB, int iC, Element* pSource) {   // 0x00621990
    if (pElement) {
        Element* pMenu = UI_FindMenu(g_idMenuSpellmaking);
        if (!pMenu) return true;
        PropertyKey kEffect;
        kEffect.m_id = g_idMenuSpellmaking_Effect;
        MagicEffect* pEffect = (MagicEffect*)pElement->GetProperty(kEffect, 8, 0, 0).m_pPointer;
        if (UI_SpellmakingHasEffect(pEffect, -1, -1)) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x1E6), 0, true);
            return true;
        }
        PropertyKey kScroll = *(PropertyKey*)&g_idMenuSpellmaking_Scroll;
        Element* pScroll = (Element*)pMenu->GetProperty(kScroll, 8, 0, 0).m_pPointer;
        Element* pList = WidgetScrollPane_GetContentPane(pScroll);
        if (pList->m_vChildren.size() > MAX_OTHER_EFFECTS) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x219), 0, true);
            return true;
        }
        pMenu->TimingUpdate();
        Element* pRow = pList->CreateBlock(UI_PROPERTY_NULL, false);
        pRow->SetProperty(UI_PROPERTY_CLICK, (int)UI_PickSpellEffect, 0x20);
        pRow->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Effect, (int)pEffect, 8);
        pRow->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
        pRow->m_fWidthProportional = 1.0f;
        pRow->SetAutoWidth(true);
        pRow->SetAutoHeight(true);
        pRow->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(5), 1);
        pRow->SetProperty(UI_PROPERTY_BORDER_BOTTOM, ValueOf(10), 1);
        pRow->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Effect, (int)pEffect, 8);
        pRow->SetProperty(UI_PROPERTY_IS_PART, ValueOf(UI_PROPERTY_NULL), 0x10);
        if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_TARGET_SKILL) {
            UI_ShowSkillServiceList(pRow);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Start, ValueOf(0), 1);
        } else if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
            UI_OpenAttributesList(pRow);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Start, ValueOf(0), 1);
        } else {
            UI_ShowSetValuesMenu(pEffect, pRow, -1, -1, 0);
            pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Start, ValueOf(0), 1);
        }
        pMenu->PerformLayout(1);
    }
    return true;
}

bool UI_SpellmakingHasEffect(MagicEffect* pEffect, int iSkill, int iAttribute) {   // 0x006231f0
    Element* pMenu = UI_FindMenu(g_idMenuSpellmaking);
    if (pMenu) {
        PropertyKey kScroll = *(PropertyKey*)&g_idMenuSpellmaking_Scroll;
        Element* pList = WidgetScrollPane_GetContentPane(GetElementProperty(pMenu, kScroll));
        if (pList) {
            int iCount = pList->m_vChildren.size();
            int iFound = 0;
            for (int i = 0; i < iCount; i++) {
                Element* pRow = pList->m_vChildren[i];
                PropertyKey kEffect;
                kEffect.m_id = g_idMenuSpellmaking_Effect;
                MagicEffect* pOther = (MagicEffect*)pRow->GetProperty(kEffect, 8, 0, 0).m_pPointer;
                if (pEffect == pOther) {
                    if (g_auiEffectFlags[pOther->m_iID] & EFFECT_FLAG_TARGET_SKILL) {
                        PropertyKey kValue = *(PropertyKey*)&g_idMenuSpellmaking_Value;
                        if (iSkill == pRow->GetProperty(kValue, 1, 0, 0).m_iInteger) iFound++;
                    } else if (g_auiEffectFlags[pOther->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                        PropertyKey kValue = *(PropertyKey*)&g_idMenuSpellmaking_Value;
                        if (iAttribute == pRow->GetProperty(kValue, 1, 0, 0).m_iInteger) iFound++;
                    } else {
                        return true;
                    }
                }
                if (iFound > 1) return true;
            }
        }
    }
    return false;
}
