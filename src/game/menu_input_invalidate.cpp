// MenuInputController: forgetting an element that is about to be deleted.
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_brick;   // 0x007d7c60

void UI_ClearAndHideHelpMenu();        // 0x00595e30

void MenuInputController::InvalidateElementReferences(Element* pElement) {   // 0x0058ee90
    if (!pElement) return;
    MenuController* pController = g_pWorldController->m_pMenuController;
    if (pController->m_idMenuModeRequest != UI_PROPERTY_NULL && pController->m_idMenuModeRequest == pElement->m_id) pController->m_idMenuModeRequest = UI_PROPERTY_NULL;
    if (g_pWorldController->m_pMenuController->m_pMenuAtFront == pElement) g_pWorldController->m_pMenuController->m_pMenuAtFront = g_pUIMainRoot;
    if (m_akEvents[1].m_pSource == pElement) {
        m_akEvents[1].m_pSource = 0;
        m_akEvents[1].m_iType = MENU_INPUT_NONE;
        m_akEvents[1].m_iData0 = 0;
        m_akEvents[1].m_iData1 = 0;
    }
    if (m_akEvents[0].m_pSource == pElement) {
        m_akEvents[0].m_pSource = m_akEvents[1].m_pSource;
        m_akEvents[0].m_iType = m_akEvents[1].m_iType;
        m_akEvents[0].m_iData0 = m_akEvents[1].m_iData0;
        m_akEvents[0].m_iData1 = m_akEvents[1].m_iData1;
        m_akEvents[1].m_pSource = 0;
        m_akEvents[1].m_iType = MENU_INPUT_NONE;
        m_akEvents[1].m_iData0 = 0;
        m_akEvents[1].m_iData1 = 0;
    }
    if (m_pPointerMoveEventSource == pElement) m_pPointerMoveEventSource = 0;
    if (m_pPointerMovePreviousEventSource == pElement) m_pPointerMovePreviousEventSource = 0;
    if (m_pButtonPressEventSource == pElement) m_pButtonPressEventSource = 0;
    if (m_pButtonPressPreviousEventSource == pElement) m_pButtonPressPreviousEventSource = 0;
    if (m_pTextInputFocus == pElement) m_pTextInputFocus = 0;

    Element* pHelp = UI_FindHelpLayerMenu(UI_ID_HELP_MENU);
    if (pHelp && pHelp->m_bVisibleAtLastUpdate) {
        PropertyKey kBrick;
        kBrick.m_id = g_idPartHelpMenu_brick;
        Element* pHelped = (Element*)pHelp->GetProperty(kBrick, 8, 0, 0).m_pPointer;
        // The two are the same here, so their menus never differ: an original slip.
        if (pHelped == pElement && pHelped->GetTopLevelParent() != pElement->GetTopLevelParent()) UI_ClearAndHideHelpMenu();
    }

    if (m_vFrameCalls.size()) {
        for (std::vector<FrameCall>::iterator it = m_vFrameCalls.begin(); it != m_vFrameCalls.end();) {
            FrameCall kCall = *it;
            if (pElement == kCall.m_pElement) it = m_vFrameCalls.erase(it);
            else it++;
        }
    }
}
