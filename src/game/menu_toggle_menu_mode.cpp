// The menu mode key: open the menus, or leave them and drop a dragged item.
#include <game/inventory_data.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_originallocation;    // 0x007d7bc8

bool UI_InventoryOnUpdateDrag(Element* pElement, int iB, int iC, int iD, Element* pSource);

// The byte after the enabled menus: set when the key opened them. Working name.
struct MenuKeyState {
    char m_pad00[0x38];
    bool m_bOpenedByKey;    // +0x38
};

static inline Element* FindTopVisibleMenu() {
    Element* pRoot = g_pUIMainRoot;
    Element* pTop = 0;
    for (Element** it = pRoot->m_vChildren.end(); it != pRoot->m_vChildren.begin(); --it) {
        if (it[-1]->m_bVisible) {
            pTop = it[-1];
            break;
        }
    }
    return pTop;
}

static inline Element* FindCursorChild(UI_ID id) {
    Element* pFound = 0;
    for (Element** it = g_pUIHelpRoot->m_vChildren.begin(); it != g_pUIHelpRoot->m_vChildren.end(); ++it) {
        if ((*it)->m_id == id) {
            pFound = *it;
            break;
        }
    }
    return pFound;
}

// False when the top menu refuses to close.
static inline bool SendUnfocus(Element* pMenu) {
    typedef bool (__cdecl* Handler)(Element*, Property, int, int, Element*);
    Handler pfnHandler = (Handler)pMenu->GetProperty(UI_PROPERTY_UNFOCUS, 0x20, 0, 0).m_pPointer;
    if (pfnHandler) return pfnHandler(pMenu, UI_PROPERTY_UNFOCUS, 0, 0, 0);
    return true;
}

// NOT MATCHING YET (0x00594c10): 361 bytes, ours 362: after m_bOpenedByKey the
// original reloads the menu controller into edx, ours into eax.
void __cdecl UI_ToggleMenuMode(bool bKeyboard) {   // 0x00594c10
    if (g_pWorldController->GetMobilePlayer()->m_bControlsDisabled) return;
    if (g_pWorldController->m_bFlagMenuMode) {
        if (g_pWorldController->m_bFlagEventMenuModeOff) {
            Element* pTop = FindTopVisibleMenu();
            if (pTop && !SendUnfocus(pTop)) return;
        }
        g_pWorldController->m_pMenuController->m_bFlagClearHelpMenu = true;
        Element* pCursor = FindCursorChild((UI_ID)UI_ID_CURSOR_ICON);
        if (pCursor) {
            PropertyKey kKey;
            kKey.m_id = g_idPartHelpMenu_originallocation;
            InventoryTile* pTile = (InventoryTile*)pCursor->GetProperty(kKey, 8, 0, 0).m_pPointer;
            pTile->m_iTileType = 2;
            UI_InventoryOnUpdateDrag(0, 0, 1, 1, 0);
        }
        if (g_pWorldController->m_bFlagMenuMode) g_pWorldController->m_bFlagEventMenuModeOff = true;
    } else {
        if (bKeyboard) {
            ((MenuKeyState*)g_pWorldController->m_pMenuController)->m_bOpenedByKey = true;
            g_pWorldController->m_pMenuController->m_idMenuModeRequest = (UI_ID)0x80B4;
        }
        if (!g_pWorldController->m_bFlagMenuMode) g_pWorldController->m_bFlagEventMenuModeOn = true;
    }
}
