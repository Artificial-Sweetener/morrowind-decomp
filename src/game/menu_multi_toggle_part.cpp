// Showing or hiding a part of the HUD (the multi menu). The name is a working
// name from the function's own error message.
#include <game/debug.h>
#include <game/ui.h>

extern UI_ID g_idMenuMulti_fillbars_layout;         // 0x007d4b3e
extern UI_ID g_idMenuMulti_weapon_layout;           // 0x007d49fc
extern UI_ID g_idMenuMulti_magic_icons_box;         // 0x007d4a34
extern UI_ID g_idMenuMap_panel;                     // 0x007d45ae

void UI_LayoutMultiMenu(int iUnknown);                    // 0x005f43a0

// The multi menu, created first if it does not exist yet.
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

// The weapon and magic keys are read as dwords. The other two use a local ID.
void __cdecl UI_ToggleMultiMenuPart(int iPart, int iVisible) {   // 0x005f65f0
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
        SetPartVisible(*(PropertyKey*)&g_idMenuMulti_magic_layout, iVisible);
        break;
    case 3: {
        PropertyKey kMap;
        kMap.m_id = g_idMenuMap_panel;
        SetPartVisible(kMap, iVisible);
        break;
    }
    default:
        DebugTrace("@#$ ERROR! Bad TogglePart index number! (%i)", iPart);
        break;
    }
}
