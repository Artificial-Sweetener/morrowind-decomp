// The tooltip of a magic effect in the enchanting and spellmaking menus' lists.
// Function names are working names.
#include <stdio.h>
#include <string.h>
#include <game/magic_effect.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment_Effect;            // 0x007d36ba
extern UI_ID g_idMenuSpellmaking_Effect;            // 0x007d698e
extern int g_aiMagicEffectNameSettings[];           // 0x0079454c
extern int g_aiMagicSchoolNameSettings[];           // 0x00794788: working name
extern char g_szIconPathFormat[];                   // 0x00775a78: "%s\\%s"
extern char g_szIconsDir[];                         // 0x00775a80: "Icons"
extern char g_szDefaultIconFormat[];                // 0x00775a64: "%s\\Default Icon.tga"

class StringOwner {
public:
    void FreeStringIfOwned();                       // 0x004a9960
};

Element* __cdecl CreateTooltipMenu(UI_ID id);       // 0x00595a40
int ResolveAssetPath(const char* pcPath, char* pcFound);   // 0x0047a960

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

static inline void SetFixedWidth(Element* pElement, int iWidth) {
    if (pElement->m_iMaxWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iWidth;
    pElement->SetWidth(iWidth);
}

static inline const char* GetEffectName(int iEffect) {
    return (const char*)g_pWorldController->GetGameSettingValue(g_aiMagicEffectNameSettings[iEffect]);
}

#define SHOW_EFFECT_HELP(Name, entry) \
bool __cdecl Name(Element* pElement, int iA, int iB, int iC, Element* pSource) { \
    Element* pHelp = CreateTooltipMenu(UI_ID_HELP_MENU); \
    PropertyKey kEffect; \
    kEffect.m_id = entry; \
    MagicEffect* pEffect = (MagicEffect*)pSource->GetProperty(kEffect, 8, 0, 0).m_pPointer; \
    if (pEffect) { \
        Element* pBlock = pHelp->CreateBlock(UI_PROPERTY_NULL, false); \
        pBlock->SetAutoWidth(true); \
        pBlock->SetAutoHeight(true); \
        pBlock->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2); \
        pBlock->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10); \
        SetFixedWidth(pBlock, 432); \
        pBlock->m_iBorderLeft = 8; \
        pBlock->m_iBorderTop = 8; \
        char* pcPath = g_kThreadSafeStringBuffer.Get(); \
        char* pcName = g_kThreadSafeStringBuffer.GetSecondary(); \
        char cEmpty = 0; \
        /* The large icon's name has "B_" after the folder. */ \
        int iFolderEnd = 0; \
        int i; \
        for (i = 0; pEffect->m_szIcon[i]; i++) { \
            if (pEffect->m_szIcon[i] == '\\') iFolderEnd = i; \
        } \
        int iOut = 0; \
        for (i = 0; pEffect->m_szIcon[i]; i++) { \
            pcName[iOut++] = pEffect->m_szIcon[i]; \
            if (i == iFolderEnd) { \
                pcName[iOut++] = 'B'; \
                pcName[iOut++] = '_'; \
            } \
        } \
        pcName[iOut] = 0; \
        if (strlen(pcName) == 0) cEmpty = 1; \
        sprintf(pcPath, g_szIconPathFormat, g_szIconsDir, pcName); \
        if (!ResolveAssetPath(pcPath, 0) || cEmpty) sprintf(pcPath, g_szDefaultIconFormat, g_szIconsDir); \
        Element* pImage = pBlock->CreateImage(UI_PROPERTY_NULL, pcPath, false); \
        pImage->m_iBorderTop = 2; \
        pImage->SetProperty(UI_PROPERTY_WIDTH, ValueOf(32), 1); \
        pImage->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(32), 1); \
        Element* pText = pBlock->CreateBlock(UI_PROPERTY_NULL, false); \
        pText->SetAutoHeight(true); \
        pText->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10); \
        pText->m_iBorderLeft = 8; \
        SetFixedWidth(pText, 400); \
        sprintf(pcPath, "%s", GetEffectName(pEffect->m_iID)); \
        Element* pLabel = pText->CreateLabel(UI_PROPERTY_NULL, pcPath, false, false); \
        pLabel->SetPaletteColour((UI_ID)UI_PROPERTY_HEADER_COLOR); \
        sprintf(pcPath, "%s:  %s", g_pWorldController->GetGameSettingValue(0x3A3), \
                g_pWorldController->GetGameSettingValue(g_aiMagicSchoolNameSettings[pEffect->m_iSchool])); \
        pText->CreateLabel(UI_PROPERTY_NULL, pcPath, false, false); \
        if (pEffect->GetDescription()) { \
            pBlock = pHelp->CreateBlock(UI_PROPERTY_NULL, false); \
            SetFixedWidth(pBlock, 432); \
            pBlock->m_iBorderTop = 6; \
            pBlock->m_iBorderLeft = 8; \
            pBlock->m_iBorderBottom = 8; \
            pBlock->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2); \
            pBlock->SetAutoHeight(true); \
            pBlock->m_fHeightProportional = 1.0f; \
            pBlock->CreateLabel(UI_PROPERTY_NULL, pEffect->GetDescription(), false, false); \
            ((StringOwner*)pEffect)->FreeStringIfOwned(); \
        } \
    } \
    return true; \
}

SHOW_EFFECT_HELP(UI_EnchantEffectHelp, g_idMenuEnchantment_Effect)       // 0x005c6650
SHOW_EFFECT_HELP(UI_SpellmakingEffectHelp, g_idMenuSpellmaking_Effect)   // 0x00622e70
