// MenuInputController: what the mouse does to the menus.
#include <math.h>
#include <game/input_controller.h>
#include <game/menu_input_inlines.h>

extern bool g_bPointerDragging;        // 0x007d207d

const int MOUSE_AXIS_WHEEL = 3;
const int WHEEL_STEP = 120;            // WHEEL_DELTA

void UI_ExtendHelpLifespan();          // 0x0063fc50
void UI_ClearAndHideHelpMenu();        // 0x00595e30

static inline bool WasButtonUsed() {
    return g_pWorldController->m_pInputController->TestMouseButton(0, KEY_DOWN_THIS_FRAME)
        || g_pWorldController->m_pInputController->TestMouseButton(0, KEY_UP_THIS_FRAME);
}

void MenuInputController::UpdateMouse(bool bForce) {   // 0x0058e9e0
    MouseController* pMouse = g_pWorldController->m_pMouseController;
    int iX = (int)pMouse->m_fCursorX;
    int iY = (int)pMouse->m_fCursorY;
    int iWheel = g_pWorldController->m_pInputController->GetMouseMovement(MOUSE_AXIS_WHEEL);
    if (g_pWorldController->m_pInputController->m_bWaitingForBinding) {
        g_pWorldController->m_pInputController->CaptureBinding(-1);
        return;
    }
    int iMoved = m_bFlagUpdateOnMouseReleased | bForce;
    if (iX != m_iLastMouseX) iMoved = 1;
    if (iY != m_iLastMouseY) iMoved = 1;
    UI_ExtendHelpLifespan();
    if (iMoved) {
        if (g_bPointerDragging) {
            m_iLastMouseX = iX;
            m_iLastMouseY = iY;
            if (m_pPointerMoveEventSource) m_pPointerMoveEventSource->DispatchInputEvent(UI_PROPERTY_STILL_PRESSED, iX, iY, m_pPointerMoveEventSource);
        } else {
            Element* pUnder = FindElementUnderCursor();
            if (m_pPointerMoveEventSource == pUnder && pUnder) {
                m_iLastMouseX = iX;
                m_iLastMouseY = iY;
            } else {
                m_pPointerMovePreviousEventSource = m_pPointerMoveEventSource;
                m_pPointerMoveEventSource = pUnder;
                if (m_pPointerMovePreviousEventSource) {
                    SetPendingEvent(MENU_INPUT_POINTER_LEAVE, iX, iY, m_pPointerMovePreviousEventSource);
                    if (pUnder) {
                        m_akEvents[1].m_iType = MENU_INPUT_POINTER_ENTER;
                        m_akEvents[1].m_iData0 = iX;
                        m_akEvents[1].m_iData1 = iY;
                        m_akEvents[1].m_pSource = pUnder;
                    }
                    if (!WasButtonUsed()) return;
                    ProcessEvents();
                } else if (pUnder) {
                    SetPendingEvent(MENU_INPUT_POINTER_ENTER, iX, iY, pUnder);
                    if (!WasButtonUsed()) return;
                    ProcessEvents();
                }
                if (!pUnder) UI_ClearAndHideHelpMenu();
            }
        }
    }
    if (g_pWorldController->m_pInputController->TestMouseButton(0, KEY_DOWN_THIS_FRAME)) {
        m_pMouseDownSource = m_pPointerMoveEventSource;
        SetPendingEvent(MENU_INPUT_MOUSE_DOWN, iX, iY, m_pPointerMoveEventSource);
    } else if (g_pWorldController->m_pInputController->TestMouseButton(0, KEY_UP_THIS_FRAME)) {
        SetPendingEvent(MENU_INPUT_MOUSE_UP, iX, iY, m_pPointerMoveEventSource);
        m_bFlagUpdateOnMouseReleased = true;
    } else if (iWheel > 0) {
        SetPendingEvent(MENU_INPUT_WHEEL_UP, (int)ceil(iWheel / WHEEL_STEP), iWheel, m_pPointerMoveEventSource);
    } else if (iWheel < 0) {
        SetPendingEvent(MENU_INPUT_WHEEL_DOWN, (int)ceil(iWheel / WHEEL_STEP), iWheel, m_pPointerMoveEventSource);
    } else if (g_pWorldController->m_pInputController->TestMouseButton(0, KEY_IS_DOWN) && !g_bPointerDragging) {
        SetPendingEvent(MENU_INPUT_MOUSE_HELD, iX, iY, m_pPointerMoveEventSource);
    }
    m_iLastMouseX = iX;
    m_iLastMouseY = iY;
}
