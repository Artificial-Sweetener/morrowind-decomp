// Recalculate the enchanting menu's charge, price and per-effect chances.
#include <stdio.h>
#include <string.h>
#include <game/inventory_data.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment_Area;
extern UI_ID g_idMenuEnchantment_Cost;
extern UI_ID g_idMenuEnchantment_Duration;
extern UI_ID g_idMenuEnchantment_EnchantmentCost;
extern UI_ID g_idMenuEnchantment_Icon;
extern UI_ID g_idMenuEnchantment_MagHigh;
extern UI_ID g_idMenuEnchantment_MagLow;
extern UI_ID g_idMenuEnchantment_casttype;
extern UI_ID g_idMenuEnchantment_chance;
extern UI_ID g_idMenuEnchantment_currentcharge;
extern bool g_bEnchantingService;
extern int g_iUnknown7D35F4; // 0x007d35f4: merchant's price
extern int g_aiEffectRangeNameSettings[];
extern char g_szFormatInt775D8C[]; // "%d"

class UI_Merchant {
public:
    int GetBuyPrice(int iValue, int iUnknown); // 0x0052aa50: working name
};

void UI_UpdateEnchantmentCost(int iCost);

// Game settings for the service price, chance and constant effect duration.
enum {
    ENCHANTMENT_VALUE_MULT = 0x1D4,
    ENCHANTMENT_CHANCE_MULT = 0x420,
    CONSTANT_DURATION_MULT = 0x453
};

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline int GetRowInt(Element* pRow, int iKey) {
    return pRow->GetProperty(iKey, 1, 0, 0).m_iInteger;
}

static inline int GetEffectValue(Element* pElement) {
    PropertyKey kValue;
    kValue.m_id = g_idMenuEnchantment_Effect;
    return pElement->GetProperty(*(int*)&kValue, 1, 0, 0).m_iInteger;
}

void TES3_UI_UpdateEnchantingMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (!pMenu) return;
    Element* pList = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_Icon);
    if (!pList) return;
    pMenu->TimingUpdate();
    std::vector<Element*>::iterator it = pList->m_vChildren.begin();
    Element* pCharge = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_currentcharge);
    Element* pCost = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_Cost);
    Element* pEnchantmentCost = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_EnchantmentCost);
    PropertyValue kUnset;
    kUnset.m_fFloat = 99999.0f;
    pEnchantmentCost->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, kUnset, 2);
    Element* pType = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_casttype);
    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, ValueOf(0), 1);
    pCost->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Cost, ValueOf(0), 1);
    float fTotal = 0.0f;
    for (; it != pList->m_vChildren.end(); ++it) {
        Element* pRow = *it;
        PropertyKey kEffect;
        kEffect.m_id = g_idMenuEnchantment_Effect;
        MagicEffect* pEffect = (MagicEffect*)pRow->GetProperty(*(int*)&kEffect, 8, 0, 0).m_pPointer;
        if (pEffect) {
            float fBaseCost = pEffect->m_fBaseMagickaCost;
            const char* pcRange = pRow->GetText();
            int iArea = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_Area);
            int iDuration = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_Duration);
            int iLow = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_MagLow);
            PropertyKey kHigh;
            kHigh.m_id = g_idMenuEnchantment_MagHigh;
            int iHigh = GetRowInt(pRow, *(int*)&kHigh);
            if (!iArea) iArea = 1;
            if (!iDuration) iDuration = 1;
            if (!iLow) iLow = 1;
            if (!iHigh) iHigh = 1;
            if (GetRowInt(pType, *(int*)&g_idMenuEnchantment_casttype) == ENCHANTMENT_CAST_CONSTANT) {
                if (iLow <= 1 && iHigh <= 1 && iArea <= 1) iDuration = 100;
                else iDuration = (int)g_pWorldController->GetFloatGameSetting(CONSTANT_DURATION_MULT);
            }
            // The target range multiplier applies to the running total.
            fTotal += g_pWorldController->GetFloatGameSetting(GMST_fEffectCostMult)
                      * ((((float)iHigh + iLow) * 0.5f) * (fBaseCost * 0.1f) * iDuration
                         + (fBaseCost * 0.05f) * iArea);
            if (fTotal < 1.0f) fTotal = 1.0f;
            if (!_stricmp(pcRange, (const char*)g_pWorldController->GetGameSettingValue(g_aiEffectRangeNameSettings[2]))) {
                fTotal *= 1.5f;
            }
            int iCharge = GetEffectValue(pCharge);
            Property eCharge = (Property)(unsigned short)g_idMenuEnchantment_Effect;
            pCharge->SetProperty(eCharge, ValueOf((int)(iCharge + fTotal)), 1);
            float fSkill = g_pWorldController->GetMobilePlayer()->GetSkillStatistic(SKILL_ENCHANT)->GetCurrent();
            int iChance = (int)(fSkill - g_pWorldController->GetFloatGameSetting(ENCHANTMENT_CHANCE_MULT) * fTotal);
            pRow->SetProperty((Property)(unsigned short)g_idMenuEnchantment_chance, iChance, 1);
        }
    }
    if (g_bEnchantingService) {
        Element* pRoot = pCost->GetTopLevelParent();
        pRoot->TimingUpdate();
        g_iUnknown7D35F4 = (int)(g_pWorldController->GetFloatGameSetting(ENCHANTMENT_VALUE_MULT) * fTotal);
        MobileActor* pMerchant = GetBarterActor();
        g_iUnknown7D35F4 = ((UI_Merchant*)pMerchant)->GetBuyPrice(g_iUnknown7D35F4, 1);
        char* pcPrice = g_kThreadSafeStringBuffer.Get();
        sprintf(pcPrice, g_szFormatInt775D8C, g_iUnknown7D35F4);
        pCost->SetText(pcPrice);
        pCost->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, g_iUnknown7D35F4, 1);
        pRoot->PerformLayout(1);
    }
    // The price field stores the integer under Effect and the displayed
    // float under Cost. The two properties have distinct keys.
    char* pcText = g_kThreadSafeStringBuffer.Get();
    PropertyKey kCost;
    kCost.m_id = g_idMenuEnchantment_Effect;
    fTotal = (float)pCost->GetProperty(*(int*)&kCost, 1, 0, 0).m_iInteger;
    sprintf(pcText, g_szFormatInt775D8C, (int)fTotal);
    pCost->SetText(pcText);
    pCost->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Cost, ValueOf(fTotal), 2);
    sprintf(pcText, g_szFormatInt775D8C, GetEffectValue(pCharge));
    pCharge->SetText(pcText);
    UI_UpdateEnchantmentCost(GetEffectValue(pCharge));
    pMenu->PerformLayout(1);
}
