// Toggle the HUD part associated with the clicked menu title button.
#include <game/debug.h>
#include <game/ui.h>

extern UI_ID g_idMenuMulti_title_button_1;
extern UI_ID g_idMenuMulti_title_button_2;
extern UI_ID g_idMenuMulti_fillbars_layout;
extern UI_ID g_idMenuMulti_weapon_layout;
extern UI_ID g_idMenuMulti_magic_icons_box;
extern UI_ID g_idMenuMap_panel;

void UI_LayoutMultiMenu(int iUnknown);
bool UI_UndockMenu(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget);   // 0x005f5df0

static inline Element* GetMultiMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuMulti);
    if (!pMenu) {
        UI_LayoutMultiMenu(1);
        pMenu = UI_FindMenu(g_idMenuMulti);
    }
    pMenu->TimingUpdate();
    return pMenu;
}

static inline void ShowPart(PropertyKey id) {
    Element* pPart = GetMultiMenu()->FindChild(id);
    pPart->SetFlag57F2(1);
}

static inline int GetMenuIndex(UI_ID id) {
    if (id == g_idMenuStat) return 0;
    if (id == g_idMenuInventory) return 1;
    if (id == g_idMenuMagic) return 2;
    if (id == g_idMenuMap) return 3;
    return -1;
}

// The weapon and magic keys are read as dwords. The other two use a local ID.
static inline void ShowMenuParts(int iPart) {
    switch (iPart) {
    case 0: {
        PropertyKey kFillbars;
        kFillbars.m_id = g_idMenuMulti_fillbars_layout;
        ShowPart(kFillbars);
        break;
    }
    case 1:
        ShowPart(*(PropertyKey*)&g_idMenuMulti_weapon_layout);
        break;
    case 2:
        ShowPart(*(PropertyKey*)&g_idMenuMulti_magic_icons_box);
        ShowPart(*(PropertyKey*)&g_idMenuMulti_magic_layout);
        break;
    case 3: {
        PropertyKey kMap;
        kMap.m_id = g_idMenuMap_panel;
        ShowPart(kMap);
        break;
    }
    default:
        DebugTrace("@#$ ERROR! Bad TogglePart index number! (%i)", iPart);
        break;
    }
}

bool UI_ToggleMenuFromTitleButton(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget) {   // 0x005f62e0
    Element* pMenu = pSource->GetTopLevelParent();
    if (pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_DOCKED, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
        UI_UndockMenu(pSource, iEvent, iData0, iData1, pWidget);
    } else {
        Element* pRoot = pSource->GetTopLevelParent();
        bool bPending = pRoot->m_iUpdateReqTimestamp != 0;
        pRoot->TimingUpdate();
        Element* pUp = pRoot->Get58(g_idMenuMulti_title_button_1);
        pUp->SetFlag57F2(1);
        Element* pDown = pRoot->Get58(g_idMenuMulti_title_button_2);
        pDown->SetFlag57F2(0);
        PropertyValue kTrue;
        kTrue.m_iInteger = UI_PROPERTY_TRUE;
        pRoot->SetProperty(UI_PROPERTY_MENU_IS_DOCKED, kTrue, 0x10);
        ShowMenuParts(GetMenuIndex(pRoot->m_id));
        if (!bPending) pRoot->PerformLayout(1);
    }
    UI_SaveMenuPosition(pMenu, UI_PROPERTY_NULL);
    return true;
}
