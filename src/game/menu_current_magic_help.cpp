// The tooltip over the HUD's weapon and magic icons.
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_weapon_icon;    // 0x007d4aa8
extern UI_ID g_idMenuMulti_magic_icon;     // 0x007d4b54
extern UI_ID g_idPartHelpMenu_main;        // 0x007d7b60
extern UI_ID g_idPartHelpMenu_extra;       // 0x007d7c30
extern UI_ID g_idPartHelpMenu_object;      // 0x007d7c50

Element* CreateTooltipMenu(UI_ID id);      // 0x00595a40

static inline bool IsWerewolf(MobilePlayer* p) { return (p->m_uiActorFlags >> 10) & 1; }

static inline void BuildHandIconPath(char* pcPath, const char* pcIcon) {
    bool bEmpty = false;
    if (!strlen(pcIcon)) bEmpty = true;
    sprintf(pcPath, "%s\\%s", "Icons", pcIcon);
    if (!ResolveAssetPath(pcPath, 0) || bEmpty) sprintf(pcPath, "%s\\Default Icon.tga", "Icons");
}

bool UI_CurrentMagicHelpEvent(Element* pElement, int iEvent, int iA, int iB, Element* pSource) {   // 0x005f6ee0
    Element* pIcon = pSource->FindChild(g_idMenuMulti_weapon_icon);
    if (!pIcon) pIcon = pSource->FindChild(g_idMenuMulti_magic_icon);
    if (pIcon) {
        PropertyKey kObject;
        kObject.m_id = g_idPartHelpMenu_object;
        void* pObject = pIcon->GetProperty(kObject, 8, 0, 0).m_pPointer;
        PropertyKey kExtra;
        kExtra.m_id = g_idPartHelpMenu_extra;
        void* pExtra = pIcon->GetProperty(kExtra, 8, 0, 0).m_pPointer;
        if (pObject) {
            g_pWorldController->m_pMenuController->m_pMenuInputController->DisplayObjectTooltip(pObject, pExtra, 1);
            return true;
        } else {
            char* pcPath = g_kThreadSafeStringBuffer.Get();
            Element* pHelp = CreateTooltipMenu(UI_ID_HELP_MENU);
            Element* pMain = pHelp->FindChild(g_idPartHelpMenu_main);
            PropertyValue kValue;
            kValue.m_iInteger = 0xFFFF80CB;
            pMain->SetProperty((Property)0xFFFF8059, kValue, 0x10);
            if (!IsWerewolf(g_pWorldController->GetMobilePlayer())) {
                BuildHandIconPath(pcPath, "k\\Stealth_HandToHand.tga");
            } else {
                BuildHandIconPath(pcPath, "k\\Tx_WereWolf_Hand.dds");
            }
            Element* pImage = pMain->CreateImage(g_idMenuMulti_weapon_icon, pcPath, false);
            pImage->m_iBorderRight = 8;
            pMain->CreateLabel(UI_PROPERTY_NULL, (const char*)g_pWorldController->GetGameSettingValue(0x39A), false, false);
        }
    }
    return true;
}
