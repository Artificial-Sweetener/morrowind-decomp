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

// NOT MATCHING YET (0x0058e8a0): the right size (283 bytes), registers only.
// The original keeps zero in ebx (xor ebx,ebx before ReadButtonPressed, and
// returns false with mov al,bl) and the key state in edi; ours swaps them,
// and the repeat block's stores follow. Tried: a bool result (constant
// folded, or spilled when set in the branches), declaration order and
// types for the key state, != 0 tests, and the helper's store order.
// The focus test inside each key condition and the inline QueueEvent
// fixed the size and the load order.
bool MenuInputController::KeyboardInput() {   // 0x0058e8a0
    m_fRepeatKeyTimer += g_pWorldController->m_fDeltaTime;
    DWORD dwKey;
    int iPressed = g_pWorldController->m_pInputController->ReadButtonPressed(&dwKey);
    if (m_pTextInputFocus) {
        if (!iPressed && m_iRepeatKeyCode) {
            Element* pMenu = m_pTextInputFocus->GetTopLevelParent();
            if (pMenu->GetProperty(UI_PROPERTY_REPEAT_KEYS, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE && m_fRepeatKeyTimer > 0.85f) {
                SetPendingEvent(MENU_INPUT_KEY, m_iRepeatKeyCode, 0, m_pTextInputFocus);
                m_fRepeatKeyTimer = 0.8f;
                return true;
            }
        }
        if (!m_iRepeatKeyCode) m_fRepeatKeyTimer = 0.0f;
    }
    if (iPressed) {
        int iKey = TranslateKey(iPressed, dwKey);
        if (m_pTextInputFocus && iKey == TEXT_KEY_ENTER) {
            SetPendingEvent(MENU_INPUT_KEY_ENTER, iKey, 0, m_pTextInputFocus);
        } else if (m_pTextInputFocus && iKey) {
            SetPendingEvent(MENU_INPUT_KEY, iKey, 0, m_pTextInputFocus);
        } else {
            return false;
        }
        m_fRepeatKeyTimer = 0.0f;
        return true;
    }
    return false;
}
