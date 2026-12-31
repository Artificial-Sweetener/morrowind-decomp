// The quick menu's icons for a spell and for an item.
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/object.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/ui_id.h>

extern UI_ID g_idMenuQuick_count;    // 0x007d55ec: working name

// The large icon's name has "B_" after the folder.
static inline void BuildLargeIconName(const char* pcIcon, char* pcName) {
    sprintf(pcName, ".");
    int iFolderEnd = 0;
    int i;
    for (i = 0; pcIcon[i]; ++i) {
        if (pcIcon[i] == '\\') iFolderEnd = i;
    }
    i = 0;
    int iOut = 0;
    for (; pcIcon[i]; ++i) {
        pcName[iOut++] = pcIcon[i];
        if (i == iFolderEnd) {
            pcName[iOut++] = 'B';
            pcName[iOut++] = '_';
        }
    }
    pcName[iOut] = 0;
}

// NOT MATCHING YET (0x00607a40): 369 bytes, 2 differ: the folder-end counter
// is zeroed one instruction before `add esp,8` after sprintf, not after it.
void UI_QuickMenuShowSpell(Element* pIcon, void* pSpell) {   // 0x00607a40
    if (pSpell) {
        pIcon->DestroyChildren();
        char* pcPath = g_kThreadSafeStringBuffer.Get();
        bool bEmpty = false;
        MagicEffect* pEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(((Spell*)pSpell)->m_akEffects[0].m_sEffectID);
        const char* pcEffectIcon = pEffect->m_szIcon;
        char* pcName = g_kThreadSafeStringBuffer.GetSecondary();
        BuildLargeIconName(pcEffectIcon, pcName);
        if (!strlen(pcName)) bEmpty = true;
        sprintf(pcPath, "%s\\%s", "Icons", pcName);
        if (!ResolveAssetPath(pcPath, 0) || bEmpty) sprintf(pcPath, "%s\\Default Icon.tga", "Icons");

        Element* pFrame = pIcon->CreateImage(UI_RegisterID(pcPath), "Textures\\menu_icon_select_magic.tga", false);
        pIcon->m_iPaddingLeft = 4;
        pFrame->SetWidth(44);
        pFrame->SetHeight(44);
        pFrame->m_iBorderAllSides = 5;
        pFrame->m_bFlagConsumeMouseEvents = false;
        Element* pImage = pFrame->CreateImage(UI_PROPERTY_NULL, pcPath, false);
        pImage->SetWidth(32);
        pImage->SetHeight(32);
        pImage->m_iBorderAllSides = 6;
        pImage->m_bFlagExtendImageToBounds = true;
        pImage->m_bFlagConsumeMouseEvents = false;
    }
}

void UI_QuickMenuShowItem(Element* pIcon, void* pObject, void* pData, int iUnknown) {   // 0x00607830
    if (pObject) {
        Object* pItem = (Object*)pObject;
        pIcon->DestroyChildren();
        int iSelectionType = 0xFFFF80BE;
        if (pItem->GetEnchantment()) iSelectionType = 0xFFFF80BD;
        PropertyKey kCount = *(PropertyKey*)&g_idMenuQuick_count;
        int iCount = pIcon->GetProperty(kCount, 1, 0, 0).m_iInteger;
        char* pcPath = g_kThreadSafeStringBuffer.Get();
        bool bEmpty = false;
        pItem->GetIconPath();
        if (!strlen(pItem->GetIconPath())) bEmpty = true;
        sprintf(pcPath, "%s\\%s", "Icons", pItem->GetIconPath());
        if (!ResolveAssetPath(pcPath, 0) || bEmpty) sprintf(pcPath, "%s\\Default Icon.tga", "Icons");

        Element* pFrame = pIcon->CreateImage(UI_RegisterID(pcPath), "Textures\\menu_icon_none.tga", false);
        pFrame->SetWidth(50);
        pFrame->SetHeight(50);
        pFrame->m_iBorderAllSides = 0;
        pFrame->m_bFlagConsumeMouseEvents = false;
        pFrame->SetProperty((Property)g_idMenuQuick_count, iCount, 1);

        Element* pImage = pFrame->CreateImage(UI_PROPERTY_NULL, pcPath, false);
        pImage->SetWidth(32);
        pImage->SetHeight(32);
        PropertyValue kValue;
        kValue.m_iInteger = (int)0xFFFF8064;
        pImage->SetProperty((Property)0xFFFF8064, kValue, 0x10);
        kValue.m_iInteger = 12;
        pImage->SetProperty((Property)0xFFFF806A, kValue, 1);
        kValue.m_iInteger = -12;
        pImage->SetProperty((Property)0xFFFF806B, kValue, 1);
        pImage->SetColour(0, 0, 0, -1.0f);
        pImage->m_fAbsolutePositionAlignX = 0.0f;
        pImage->m_fAbsolutePositionAlignY = 0.0f;
        pImage->m_bFlagExtendImageToBounds = true;
        pImage->m_bFlagConsumeMouseEvents = false;

        Element* pShadow = pFrame->CreateImage(UI_PROPERTY_NULL, pcPath, false);
        pShadow->SetWidth(32);
        pShadow->SetHeight(32);
        pShadow->m_iBorderAllSides = 6;
        pShadow->m_bFlagConsumeMouseEvents = false;

        if (iUnknown == 1) {
            // The magic barter icon falls into the selected icon's height.
            if ((short)iSelectionType == (short)0x80BD) {
                pFrame->SetIcon("Textures\\menu_icon_magic_barter.tga");
                pFrame->SetHeight(44);
            } else {
                pFrame->SetIcon("Textures\\menu_icon_barter.tga");
            }
        } else {
            pFrame->SetIcon("Textures\\menu_icon_select_magic_magic.tga");
            pFrame->SetHeight(44);
        }
    }
}
