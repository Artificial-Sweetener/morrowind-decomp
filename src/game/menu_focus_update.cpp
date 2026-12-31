// Moving the menu focus to the topmost visible menu.
#include <game/ui.h>
#include <game/world_controller.h>

void UI_ClearAndHideHelpMenu();                    // 0x00595e30

static inline void UI_SendMenuEvent(Element* pMenu, Property eEvent) {
    typedef void (__cdecl* Handler)(Element*, Property, int, int, Element*);
    Handler pfnHandler = (Handler)pMenu->GetProperty(eEvent, 0x20, 0, 0).m_pPointer;
    if (pfnHandler) {
        pfnHandler(pMenu, eEvent, 0, 0, pMenu);
    }
}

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

void UpdateMenuFocus() {   // 0x005958e0
    WorldController* pWorld = g_pWorldController;
    MenuController* pController = pWorld->m_pMenuController;
    const bool bMenuMode = pWorld->m_bFlagMenuMode;
    Element* pFront = pController->m_pMenuAtFront;
    Element* pTop = 0;
    if (bMenuMode) {
        pTop = FindTopVisibleMenu();
    }
    if (pFront != g_pUIMainRoot) {
        if (pFront == pTop) goto update_menu;
        if (pFront) {
            MenuInputController* pInput = pController->m_pMenuInputController;
            if (pInput->m_pPointerMoveEventSource) {
                pInput->SetPendingEvent(MENU_INPUT_POINTER_LEAVE, 0, 0, pInput->m_pPointerMoveEventSource);
                pInput->ProcessEvents();
            }
            UI_SendMenuEvent(pFront, UI_PROPERTY_LEAVE_FRONT);
        }
    }
    if (pTop) {
        UI_ClearAndHideHelpMenu();
        UI_SendMenuEvent(pTop, UI_PROPERTY_BECOME_FRONT);
    } else {
        // VC6 emits a separate zero register for the no-menu exit.
        pTop = 0;
    }
update_menu:
    g_pWorldController->m_pMenuController->m_pMenuAtFront = pTop;
}
