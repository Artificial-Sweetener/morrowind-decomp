// Update the HUD panels as the game leaves menu mode.
#include <game/debug.h>
#include <game/ui.h>

extern UI_ID g_idMenuMulti_fillbars_layout;
extern UI_ID g_idMenuMulti_weapon_layout;
extern UI_ID g_idMenuMulti_magic_icons_box;
extern UI_ID g_idMenuMap_panel;
extern UI_ID g_idMenuMulti_last_menu;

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

static inline void SetPartVisible(PropertyKey id, int iVisible) {
    Element* pPart = GetMultiMenu()->FindChild(id);
    pPart->SetFlag57F2(iVisible);
}

static inline UI_ID GetMainMenuID(int iPart) {
    if (iPart == 0) return g_idMenuStat;
    if (iPart == 1) return g_idMenuInventory;
    if (iPart == 2) return g_idMenuMagic;
    if (iPart == 3) return g_idMenuMap;
    return UI_PROPERTY_NULL;
}

static inline void SetMenuPartsVisible(int iPart, int iVisible) {
    switch (iPart) {
    case 0: {
        PropertyKey kFillbars;
        kFillbars.m_id = g_idMenuMulti_fillbars_layout;
        SetPartVisible(kFillbars, iVisible);
        break;
    }
    case 1:
        SetPartVisible(*(PropertyKey*)&g_idMenuMulti_weapon_layout, iVisible);
        break;
    case 2:
        SetPartVisible(*(PropertyKey*)&g_idMenuMulti_magic_icons_box, iVisible);
        // The magic layout uses a direct lookup only when showing it.
        if (iVisible) SetPartVisible(*(PropertyKey*)&g_idMenuMulti_magic_layout, iVisible);
        else UI_SetMultiMenuIconFlag(g_idMenuMulti_magic_layout, iVisible);
        break;
    case 3:
        UI_SetMultiMenuIconFlag(g_idMenuMap_panel, iVisible);
        break;
    default:
        DebugTrace("@#$ ERROR! Bad TogglePart index number! (%i)", iPart);
        break;
    }
}

bool UI_MultiMenuLeaveMenuMode(Element* pOwner) {   // 0x005f6b40
    Element* pHud = pOwner->GetTopLevelParent();
    pHud->TimingUpdate();
    PropertyValue kLast;
    kLast.m_iInteger = -1;
    pHud->SetProperty((unsigned short)g_idMenuMulti_last_menu, kLast, 1);

    // Collect the four windows before changing any of the HUD panels.
    Element* apMenus[4];
    for (int i = 0; i < 4; ++i) {
        apMenus[i] = UI_FindMenu(GetMainMenuID(i));
    }
    for (int iPart = 0; iPart < 4; ++iPart) {
        if (!apMenus[iPart]) continue;
        if (apMenus[iPart]->GetProperty((int)UI_PROPERTY_MENU_IS_DOCKED, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
            SetMenuPartsVisible(iPart, 1);
        } else {
            SetMenuPartsVisible(iPart, 0);
        }
    }
    return true;
}
