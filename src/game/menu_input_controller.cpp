// The menu input controller: keyboard input and repeat.
#include <game/input_controller.h>
#include <game/ui.h>
#include <game/world_controller.h>

void MenuInputController::FlushBufferedTextEvents() {
    g_pWorldController->m_pInputController->FlushKeyboardInput();
    m_iRepeatKeyCode = 0;
}

// Expanded here; menu_pending_event.cpp has the copy that is called.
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

// Sends the key that was pressed, or the one held down again and again, to the
// element that takes text; whether there was one to send.
bool MenuInputController::KeyboardInput() {   // 0x0058e8a0
    bool bHandled = false;
    float fDelta = g_pWorldController->m_fDeltaTime;
    m_fRepeatKeyTimer += fDelta;
    DWORD dwKey;
    int iPressed = g_pWorldController->m_pInputController->ReadButtonPressed(&dwKey);
    if (m_pTextInputFocus) {
        if (!iPressed && m_iRepeatKeyCode) {
            Element* pMenu = m_pTextInputFocus->GetTopLevelParent();
            if (pMenu->GetProperty(UI_PROPERTY_REPEAT_KEYS, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE && m_fRepeatKeyTimer > 0.85f) {
                SetPendingEvent(MENU_INPUT_KEY, m_iRepeatKeyCode, 0, m_pTextInputFocus);
                m_fRepeatKeyTimer = 0.8f;
                bHandled = true;
            }
        }
        if (!bHandled && !m_iRepeatKeyCode) m_fRepeatKeyTimer = 0.0f;
    }
    if (iPressed) {
        int iKey = TranslateKey(iPressed, dwKey);
        if (m_pTextInputFocus && iKey == TEXT_KEY_ENTER) {
            SetPendingEvent(MENU_INPUT_KEY_ENTER, iKey, 0, m_pTextInputFocus);
            m_fRepeatKeyTimer = 0.0f;
            bHandled = true;
        } else if (m_pTextInputFocus && iKey) {
            SetPendingEvent(MENU_INPUT_KEY, iKey, 0, m_pTextInputFocus);
            m_fRepeatKeyTimer = 0.0f;
            bHandled = true;
        }
    }
    return bHandled;
}
