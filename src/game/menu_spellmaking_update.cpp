// The costs and chance the spellmaking menu shows, worked out again after a change.
#include <stdio.h>
#include <string.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuSpellmaking;                   // 0x007d698c
extern UI_ID g_idMenuSpellmaking_Area;              // 0x007d68f2
extern UI_ID g_idMenuSpellmaking_Duration;          // 0x007d68f0
extern UI_ID g_idMenuSpellmaking_Effect;            // 0x007d698e
extern UI_ID g_idMenuSpellmaking_Icon;              // 0x007d697a
extern UI_ID g_idMenuSpellmaking_MagHigh;           // 0x007d68d8
extern UI_ID g_idMenuSpellmaking_MagLow;            // 0x007d68f4
extern UI_ID g_idMenuSpellmaking_SpellChance;       // 0x007d69c4
extern UI_ID g_idMenuSpellmaking_SpellCost;         // 0x007d690e
extern UI_ID g_idMenuSpellmaking_SpellPointCost;    // 0x007d6944
extern bool g_bSpellmakingService;                  // 0x007d69fc
extern int g_aiEffectRangeNameSettings[];           // 0x007947c8
extern char g_szFormatInt775D8C[];                  // 0x00775d8c: "%d"

class UI_Merchant {
public:
    int GetBuyPrice(int iValue, int iUnknown);      // 0x0052aa50: working name
};

MobileActor* UI_GetServiceActor();                  // 0x005bfea0
void UI_UpdateSpellmakingChance(int iA, int iB, int iC);   // 0x006224e0

// The chance shows as 0 until there is an effect.
#define NO_SPELL_CHANCE 99999.0f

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
    return (Element*)pMenu->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline int GetIntProperty(Element* pElement, PropertyKey kKey) {
    return pElement->GetProperty(kKey, 1, 0, 0).m_iInteger;
}

static inline float GetEffectValue(Element* pElement) {
    PropertyKey kValue;
    kValue.m_id = g_idMenuSpellmaking_Effect;
    return pElement->GetProperty(kValue, 2, 0, 0).m_fFloat;
}

static inline void ShowValue(Element* pElement, char* pcText, int iValue) {
    sprintf(pcText, g_szFormatInt775D8C, iValue);
    pElement->SetText(pcText);
}

#define EFFECT_PROPERTY ((Property)(unsigned short)g_idMenuSpellmaking_Effect)

void TES3_UI_UpdateSpellmakingMenu() {              // 0x00622020
    Element* pMenu = UI_FindMenu(g_idMenuSpellmaking);
    char* pcText = g_kThreadSafeStringBuffer.Get();
    if (!pMenu) return;
    PropertyKey kList;
    kList.m_id = g_idMenuSpellmaking_Icon;
    Element* pList = (Element*)pMenu->GetProperty(kList, 8, 0, 0).m_pPointer;
    if (!pList) return;
    pMenu->TimingUpdate();
    std::vector<Element*>::iterator it = pList->m_vChildren.begin();
    Element* pPoints = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellPointCost);
    PropertyKey kCost;
    kCost.m_id = g_idMenuSpellmaking_SpellCost;
    Element* pCost = (Element*)pMenu->GetProperty(kCost, 8, 0, 0).m_pPointer;
    Element* pChance = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellChance);
    pChance->SetProperty(EFFECT_PROPERTY, ValueOf(NO_SPELL_CHANCE), 2);
    pPoints->SetProperty(EFFECT_PROPERTY, ValueOf(0), 1);
    pCost->SetProperty(EFFECT_PROPERTY, ValueOf(0), 1);
    float fTotal = 0.0f;
    for (; it != pList->m_vChildren.end(); ++it) {
        Element* pRow = *it;
        PropertyKey kEffect;
        kEffect.m_id = g_idMenuSpellmaking_Effect;
        MagicEffect* pEffect = (MagicEffect*)pRow->GetProperty(kEffect, 8, 0, 0).m_pPointer;
        if (pEffect) {
            float fBaseCost = pEffect->m_fBaseMagickaCost;
            const char* pcRange = pRow->GetText();
            PropertyKey kArea;
            kArea.m_id = g_idMenuSpellmaking_Area;
            int iArea = GetIntProperty(pRow, kArea);
            int iDuration = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_Duration);
            int iLow = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_MagLow);
            int iHigh = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_MagHigh);
            if (!iArea) iArea = 1;
            if (!iDuration) iDuration = 1;
            if (!iLow) iLow = 1;
            if (!iHigh) iHigh = 1;
            fTotal += g_pWorldController->GetFloatGameSetting(GMST_fEffectCostMult)
                      * ((iDuration + 1.0f) * ((fBaseCost * 0.1f) * (((float)iHigh + iLow) * 0.5f)) + iArea * (fBaseCost * 0.05f));
            if (fTotal < 1.0f) fTotal = 1.0f;
            if (!_stricmp(pcRange, (const char*)g_pWorldController->GetGameSettingValue(g_aiEffectRangeNameSettings[2]))) {
                fTotal *= 1.5f;
            }
        }
    }
    if (g_bSpellmakingService) {
        float fCost = g_pWorldController->GetFloatGameSetting(0x1D3) * fTotal;
        pCost->SetProperty(EFFECT_PROPERTY, ValueOf(fCost), 2);
        UI_Merchant* pMerchant = (UI_Merchant*)UI_GetServiceActor();
        int iPrice = pMerchant->GetBuyPrice((int)fCost, 1);
        char* pcPrice = g_kThreadSafeStringBuffer.Get();
        sprintf(pcPrice, g_szFormatInt775D8C, iPrice);
        pCost->SetText(pcPrice);
    }
    float fPoints = GetEffectValue(pPoints);
    fPoints += fTotal;
    pPoints->SetProperty(EFFECT_PROPERTY, ValueOf(fPoints), 2);
    ShowValue(pCost, pcText, (int)GetEffectValue(pCost));
    ShowValue(pPoints, pcText, (int)GetEffectValue(pPoints));
    UI_UpdateSpellmakingChance(0, 0, 0);
    if (GetEffectValue(pChance) != NO_SPELL_CHANCE) {
        sprintf(pcText, g_szFormatInt775D8C, (int)GetEffectValue(pChance));
    } else {
        sprintf(pcText, g_szFormatInt775D8C, 0);
    }
    pChance->SetText(pcText);
    pMenu->PerformLayout(1);
}
