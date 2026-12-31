// The HUD's selected spell image, fill bar and temporary name notice.
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/menu_frame_calls.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_Spell;                // 0x007d431c
extern UI_ID g_idMenuMulti_enchantment_icon;     // 0x007d4b2e
extern UI_ID g_idMenuMulti_weapon_magic_notify;  // 0x007d4aea
extern UI_ID g_idMenuMulti_weapon_magic_timer;   // 0x007d4abe
extern char g_szDefaultIconFormat[];             // 0x00775a64
extern char g_szIconPathFormat[];                // 0x00775a78
extern char g_szIconsDir[];                      // 0x00775a80

static inline void BuildLargeMagicIconPath(const char* pcIcon, char* pcPath) {
    char* pcName = g_kThreadSafeStringBuffer.GetSecondary();
    int iFolderEnd = 0;
    int i;
    for (i = 0; pcIcon[i]; ++i) {
        if (pcIcon[i] == '\\') iFolderEnd = i;
    }
    // The large icon inserts B_ immediately after the folder separator.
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
    char cEmpty = 0;
    if (strlen(pcName) == 0) cEmpty = 1;
    sprintf(pcPath, g_szIconPathFormat, g_szIconsDir, pcName);
    if (!ResolveAssetPath(pcPath, 0) || cEmpty) {
        sprintf(pcPath, g_szDefaultIconFormat, g_szIconsDir);
    }
}

static inline void ResetMagicFillBar() {
    Element* pMenu = UI_FindMenu(g_idMenuMulti);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pBar = pMenu->FindChild(g_idMenuMulti_magic);
        PropertyValue kMax;
        kMax.m_iInteger = 1;
        pBar->SetProperty((Property)g_idPartFillbar_max, kMax, 1);
        pBar->SetPropertyInt((Property)g_idPartFillbar_current, 0);
        pBar->SetPropertyFloat((Property)g_idPartFillbar_red, UI_GetColorRed(UI_PROPERTY_MAGIC_FILL_COLOR));
        pBar->SetPropertyFloat((Property)g_idPartFillbar_green, UI_GetColorGreen(UI_PROPERTY_MAGIC_FILL_COLOR));
        pBar->SetPropertyFloat((Property)g_idPartFillbar_blue, UI_GetColorBlue(UI_PROPERTY_MAGIC_FILL_COLOR));
    }
}

static inline void SetHudIconPath(Element* pElement, const char* pcPath) {
    pElement->SetFilename(pcPath);
}

static inline void SetHudNoticeText(Element* pElement, const char* pcText) {
    pElement->SetTextString(pcText);
}

static inline void RefreshHudNoticeCall(const FrameCall& kCall) {
    g_pWorldController->m_pMenuController->m_pMenuInputController->RemoveFrameCall(kCall);
    g_pWorldController->m_pMenuController->m_pMenuInputController->AddFrameCall(kCall);
}

void UI_SetHudMagicText(const char* pcIcon, const char* pcName, int iSpell) {
    Element* pHud = UI_FindMenu(g_idMenuMulti);
    if (!pHud) return;

    Element* pLayout = pHud->FindChild(g_idMenuMulti_magic_layout);
    pLayout->SetProperty(UI_PROPERTY_HELP, (int)&UI_MultiMagicIconEvent, 0x20);
    Element* pImage = pHud->FindChild(g_idMenuMulti_magic_icon);
    pImage->SetFlag57F2(0);
    pImage->SetProperty((Property)g_idMenuMagic_Spell, iSpell, 8);

    char* pcPath = g_kThreadSafeStringBuffer.Get();
    std::string strIcon(pcIcon);
    if (strIcon.length()) {
        BuildLargeMagicIconPath(pcIcon, pcPath);
        pImage->SetFlag57F2(1);
    }
    ResetMagicFillBar();
    pHud->TimingUpdate();
    SetHudIconPath(pImage, pcPath);

    Element* pNotice = pHud->FindChild(g_idMenuMulti_weapon_magic_notify);
    if (pcName && *pcName) {
        pNotice->SetFlag57F2(1);
        SetHudNoticeText(pNotice, pcName);
        FrameCall kCall;
        kCall.m_pElement = pHud;
        kCall.m_pfnHandler = UI_WeaponNoticeTimer;
        RefreshHudNoticeCall(kCall);
        PropertyValue kSeconds;
        kSeconds.m_fFloat = 4.0f;
        pHud->SetProperty((Property)g_idMenuMulti_weapon_magic_timer, kSeconds, 2);
    } else {
        pNotice->SetFlag57F2(0);
    }
    Element* pParent = pImage->m_pParent;
    Element* pEnchantment = pParent->FindChild(g_idMenuMulti_enchantment_icon);
    pEnchantment->SetFlag57F2(0);
}
