// Undock a menu and hide its corresponding HUD parts.
#include <game/debug.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_title_button_1;
extern UI_ID g_idMenuMulti_title_button_2;
extern UI_ID g_idMenuMulti_fillbars_layout;
extern UI_ID g_idMenuMulti_weapon_layout;
extern UI_ID g_idMenuMulti_magic_icons_box;
extern UI_ID g_idMenuMap_panel;

void UI_LayoutMultiMenu(int iUnknown);

static inline Element* GetMultiMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuMulti);
    if (!pMenu) {
        UI_LayoutMultiMenu(1);
        pMenu = UI_FindMenu(g_idMenuMulti);
    }
    pMenu->TimingUpdate();
    return pMenu;
}

static inline void HidePart(PropertyKey id) {
    Element* pPart = GetMultiMenu()->FindChild(id);
    pPart->SetFlag57F2(0);
}

static inline int GetMenuIndex(UI_ID id) {
    if (id == g_idMenuStat) return 0;
    if (id == g_idMenuInventory) return 1;
    if (id == g_idMenuMagic) return 2;
    if (id == g_idMenuMap) return 3;
    return -1;
}

// The weapon and magic keys are read as dwords. The fill-bar ID uses a local key.
static inline void HideMenuParts(int iPart) {
    switch (iPart) {
    case 0: {
        PropertyKey kFillbars;
        kFillbars.m_id = g_idMenuMulti_fillbars_layout;
        HidePart(kFillbars);
        break;
    }
    case 1:
        HidePart(*(PropertyKey*)&g_idMenuMulti_weapon_layout);
        break;
    case 2:
        HidePart(*(PropertyKey*)&g_idMenuMulti_magic_icons_box);
        HidePart(*(PropertyKey*)&g_idMenuMulti_magic_layout);
        break;
    case 3:
        UI_SetMultiMenuIconFlag(g_idMenuMap_panel, 0);
        break;
    default:
        DebugTrace("@#$ ERROR! Bad TogglePart index number! (%i)", iPart);
        break;
    }
}

bool UI_UndockMenu(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget) {   // 0x005f5df0
    Element* pMenu = pSource->GetTopLevelParent();
    bool bPending = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    Element* pUp = pMenu->Get58(g_idMenuMulti_title_button_1);
    pUp->SetFlag57F2(0);
    Element* pDown = pMenu->Get58(g_idMenuMulti_title_button_2);
    pDown->SetFlag57F2(1);
    PropertyValue kFalse;
    kFalse.m_iInteger = UI_PROPERTY_FALSE;
    pMenu->SetProperty(UI_PROPERTY_MENU_IS_DOCKED, kFalse, 0x10);
    HideMenuParts(GetMenuIndex(pMenu->m_id));

    if (!g_pWorldController->GetMobilePlayer()->GetFlagWerewolf() ||
        (pMenu != UI_FindMenu(g_idMenuInventory) && pMenu != UI_FindMenu(g_idMenuMagic))) {
        pMenu->SetFlag57F2(1);
    }
    if (!bPending) pMenu->PerformLayout(1);
    return true;
}
