// Parts of MenuInputController that several of its functions expand.
#ifndef GAME_MENU_INPUT_INLINES_H
#define GAME_MENU_INPUT_INLINES_H

#include <game/mouse_controller.h>
#include <game/ui.h>
#include <game/world_controller.h>

// menu_pending_event.cpp has the copy that is called.
inline void MenuInputController::SetPendingEvent(int iType, int iData0, int iData1, Element* pSource) {
    m_akEvents[0].m_iType = iType;
    m_akEvents[0].m_iData0 = iData0;
    m_akEvents[0].m_iData1 = iData1;
    m_akEvents[0].m_pSource = pSource;
    m_akEvents[1].m_iType = 0;
    m_akEvents[1].m_iData0 = 0;
    m_akEvents[1].m_iData1 = 0;
    m_akEvents[1].m_pSource = 0;
}

inline Element* MenuInputController::FindElementUnderCursor() {
    MouseController* pMouse = g_pWorldController->m_pMouseController;
    int iX = (int)((int)pMouse->m_fCursorX + 0.5f);
    int iY = (int)((int)pMouse->m_fCursorY + 0.5f);
    Element* pRoot = g_pUIMainRoot;
    for (Element** pp = pRoot->m_vChildren.end(); pp != pRoot->m_vChildren.begin(); --pp) {
        Element* pMenu = *(pp - 1);
        if (pMenu->m_bVisible) {
            Element* pFound = FindTopElementAt(pMenu, iX, iY);
            if (pFound) return pFound;
        }
        if (pMenu->m_bVisible && pMenu->m_bFlagConsumeMouseEvents && pMenu->CheckMouseEventInElement(iX, iY)) return pMenu;
    }
    return 0;
}

#endif // GAME_MENU_INPUT_INLINES_H
