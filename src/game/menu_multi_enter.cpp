// Restore the four main menu windows when entering menu mode.
#include <game/debug.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_fillbars_layout;
extern UI_ID g_idMenuMulti_weapon_layout;
extern UI_ID g_idMenuMulti_magic_icons_box;
extern UI_ID g_idMenuMap_panel;

void UI_LayoutMultiMenu(int iUnknown);
void LoadMenuPosition(Element* pMenu, int iArg);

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

static inline Element* FindMainMenu(int iPart) {
    if (iPart == 0) return UI_FindMenu(g_idMenuStat);
    if (iPart == 1) return UI_FindMenu(g_idMenuInventory);
    if (iPart == 2) return UI_FindMenu(g_idMenuMagic);
    if (iPart == 3) return UI_FindMenu(g_idMenuMap);
    return 0;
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
        UI_SetMultiMenuIconFlag(g_idMenuMulti_magic_icons_box, iVisible);
        UI_SetMultiMenuIconFlag(g_idMenuMulti_magic_layout, iVisible);
        break;
    case 3:
        UI_SetMultiMenuIconFlag(g_idMenuMap_panel, iVisible);
        break;
    default:
        DebugTrace("@#$ ERROR! Bad TogglePart index number! (%i)", iPart);
        break;
    }
}

bool UI_MultiMenuEnterMenuMode(Element* pOwner) {   // 0x005f6830
    UI_FindMenu(g_idMenuMulti)->TimingUpdate();
    if (g_pWorldController->m_pMenuController->m_idMenuModeRequest == UI_PROPERTY_NULL) {
        Element* pHud = pOwner->GetTopLevelParent();
        pHud->TimingUpdate();
        pHud->SetFlag57F2(1);
        for (int iPart = 0; iPart < 4; ++iPart) {
            Element* pMenu = FindMainMenu(iPart);
            if (!pMenu) continue;
            LoadMenuPosition(pMenu, 0);
            if (pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_DOCKED, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
                SetMenuPartsVisible(iPart, 1);
            } else {
                SetMenuPartsVisible(iPart, 0);
            }
            if (pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
        }
    }
    return true;
}
