// MenuInputController: sending the waiting events to the elements.
#include <game/menu_input_inlines.h>

extern UI_ID g_idMenuConsole;          // 0x007d2ecc
extern bool g_bPointerDragging;        // 0x007d207d

void UI_ClearAndHideHelpMenu();        // 0x00595e30
Element* UI_GetMenuOnTop();            // 0x00595290

static inline bool IsShown(Element* pElement) {
    return pElement ? pElement->m_bVisibleAtLastUpdate : false;
}

static inline void Send(const MenuInputEvent* pEvent, Element* pElement, UI_ID idEvent) {
    pElement->DispatchInputEvent(idEvent, pEvent->m_iData0, pEvent->m_iData1, pElement);
}

// NOT MATCHING YET (0x0058f060): 1289 bytes of 1289, 500 of them different. The
// original sets each "is shown" flag to false first and has no register to spare
// for the menu on top; here the flags are set in both branches and EBX is used for
// it. Tried: the flags as a helper, a condition, ?: and an if, each on its own;
// the events sent by a helper or directly; the pressed element as a variable; the
// loop as a do loop; about 3,500 random rewrites.
void MenuInputController::ProcessEvents() {   // 0x0058f060
    for (int i = 0; i < 2; i++) {
        MenuInputEvent* pEvent = &m_akEvents[i];
        if (pEvent->m_iType == MENU_INPUT_NONE) break;
        bool bPressedHere = pEvent->m_pSource == m_pButtonPressEventSource;
        bool bShown = IsShown(pEvent->m_pSource);
        Element* pMenuOnTop = UI_GetMenuOnTop();
        // The menu on top may refuse to give up the focus; the event is lost then.
        if (bShown && pMenuOnTop && pEvent->m_pSource != pMenuOnTop && pMenuOnTop == m_pButtonPressPreviousEventSource) {
            Element* pMenu = pEvent->m_pSource->GetTopLevelParent();
            if (pMenuOnTop != pMenu && pMenu->m_id != g_idMenuConsole) {
                UIEventCallback pfnUnfocus = (UIEventCallback)pMenuOnTop->GetProperty(UI_PROPERTY_UNFOCUS, 0x20, 0, 0).m_pPointer;
                if (pfnUnfocus && !pfnUnfocus(pMenuOnTop, UI_PROPERTY_UNFOCUS, pEvent->m_iData0, pEvent->m_iData1, pMenu)) pEvent->m_pSource = 0;
            }
        }
        bShown = IsShown(pEvent->m_pSource);
        bool bPressedShown = IsShown(m_pButtonPressEventSource);
        if (pEvent->m_iType == MENU_INPUT_KEY_ENTER) {
            if (bShown) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_ENTER);
            if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) m_pButtonPressEventSource = pEvent->m_pSource;
            else m_pButtonPressEventSource = 0;
        } else if (pEvent->m_iType == MENU_INPUT_KEY) {
            if (bShown) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_KEY);
            if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) m_pButtonPressEventSource = pEvent->m_pSource;
            else m_pButtonPressEventSource = 0;
        } else if (pEvent->m_iType == MENU_INPUT_WHEEL_UP) {
            if (bShown) pEvent->m_pSource->GetTopLevelParent()->DispatchInputEvent(UI_PROPERTY_SCROLL_UP, pEvent->m_iData0, pEvent->m_iData1, pEvent->m_pSource->GetTopLevelParent());
        } else if (pEvent->m_iType == MENU_INPUT_WHEEL_DOWN) {
            if (bShown) pEvent->m_pSource->GetTopLevelParent()->DispatchInputEvent(UI_PROPERTY_SCROLL_DOWN, pEvent->m_iData0, pEvent->m_iData1, pEvent->m_pSource->GetTopLevelParent());
        } else if (pEvent->m_iType == MENU_INPUT_MOUSE_DOWN) {
            if (!m_bIsMouseButtonHeldDown && bShown) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_PRESSED);
            m_bIsMouseButtonHeldDown = true;
            if (bShown) m_pButtonPressEventSource = pEvent->m_pSource;
            else m_pButtonPressEventSource = 0;
        } else if (pEvent->m_iType == MENU_INPUT_MOUSE_UP) {
            if (m_bIsMouseButtonHeldDown && bPressedHere && bShown && !g_bPointerDragging) {
                Send(pEvent, pEvent->m_pSource, UI_PROPERTY_CLICK);
                if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_OVER);
            } else if (m_bIsMouseButtonHeldDown && !bPressedHere && bPressedShown) {
                Send(pEvent, m_pButtonPressEventSource, UI_PROPERTY_RELEASE);
                if (m_pButtonPressEventSource && m_pButtonPressEventSource->m_bVisibleAtLastUpdate) Send(pEvent, m_pButtonPressEventSource, UI_PROPERTY_IDLE);
                if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_OVER);
            } else if (m_bIsMouseButtonHeldDown && bPressedHere && bShown && g_bPointerDragging) {
                Element* pUnder = FindElementUnderCursor();
                if (m_pPointerMoveEventSource != pUnder) {
                    m_pPointerMovePreviousEventSource = m_pPointerMoveEventSource;
                    m_pPointerMoveEventSource = pUnder;
                    Send(pEvent, pEvent->m_pSource, UI_PROPERTY_RELEASE);
                    if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_IDLE);
                } else {
                    Send(pEvent, pEvent->m_pSource, UI_PROPERTY_CLICK);
                    if (pEvent->m_pSource && pEvent->m_pSource->m_bVisibleAtLastUpdate) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_OVER);
                }
                g_bPointerDragging = false;
            }
            m_bIsMouseButtonHeldDown = false;
        } else if (pEvent->m_iType == MENU_INPUT_POINTER_ENTER) {
            if (!m_bIsMouseButtonHeldDown && pEvent->m_pSource) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_OVER);
            else if (m_bIsMouseButtonHeldDown && bPressedHere && pEvent->m_pSource) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_PRESSED);
        } else if (pEvent->m_iType == MENU_INPUT_POINTER_LEAVE) {
            if (!m_bIsMouseButtonHeldDown && pEvent->m_pSource) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_IDLE);
            else if (m_bIsMouseButtonHeldDown && bPressedHere && pEvent->m_pSource) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_OVER);
        } else if (pEvent->m_iType == MENU_INPUT_MOUSE_HELD) {
            if (m_bIsMouseButtonHeldDown && bPressedHere && pEvent->m_pSource) Send(pEvent, pEvent->m_pSource, UI_PROPERTY_STILL_PRESSED);
        }
        m_pButtonPressPreviousEventSource = pMenuOnTop;
        pEvent->m_iType = MENU_INPUT_NONE;
    }
    if (g_pWorldController->m_pMenuController->m_bFlagClearHelpMenu) UI_ClearAndHideHelpMenu();
}
