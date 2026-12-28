// InputController: reading the devices and testing single keys and buttons.
// Bit 7 of a key or button is set while it is held.
#include <string.h>
#include <game/input_controller.h>
#include <game/world_controller.h>

void InputController::ReadState() {   // 0x004065e0
    int i;
    for (i = 0; i < m_iGamepadCount; i++) {
        m_akJoysticks[i].m_kPrevious = m_akJoysticks[i].m_kCurrent;
        HRESULT hr = m_appGamepads[i]->Acquire();
        if (hr == S_OK || hr == S_FALSE) {
            m_appGamepads[i]->Poll();
            m_appGamepads[i]->GetDeviceState(sizeof(JoystickState), &m_akJoysticks[i].m_kCurrent);
        } else {
            memset(&m_akJoysticks[i].m_kCurrent, 0, sizeof(JoystickState));
        }
    }
    if (m_pKeyboard) {
        memcpy(m_aucPreviousKeys, m_aucKeys, sizeof(m_aucKeys));
        HRESULT hr = m_pKeyboard->Acquire();
        if (hr == S_OK || hr == S_FALSE) {
            m_pKeyboard->Poll();
            m_pKeyboard->GetDeviceState(sizeof(m_aucKeys), m_aucKeys);
        } else {
            memset(m_aucKeys, 0, sizeof(m_aucKeys));
        }
    }
    if (m_pMouse) {
        m_kPreviousMouse = m_kMouse;
        memset(m_abDoubleClicked, 0, sizeof(m_abDoubleClicked));
        HRESULT hr = m_pMouse->Acquire();
        if (hr == S_OK || hr == S_FALSE) {
            m_pMouse->Poll();
            m_pMouse->GetDeviceState(sizeof(m_kMouse), &m_kMouse);
        } else {
            memset(&m_kMouse, 0, sizeof(m_kMouse));
        }
        for (i = 0; i <= 2; i++) {
            if ((m_kMouse.m_aucButtons[i] & 0x80) && !(m_kPreviousMouse.m_aucButtons[i] & 0x80)) {
                unsigned int uiNow = g_pWorldController->m_uiSystemTimeMillis;
                if (uiNow - m_auiLastClickTime[i] <= m_uiDoubleClickTime) {
                    m_abDoubleClicked[i] = true;
                    m_auiLastClickTime[i] = 0;
                } else {
                    m_auiLastClickTime[i] = uiNow;
                }
            }
        }
    }
}

int InputController::GetJoystickAxis(int iJoystick, int iAxis) {   // 0x00406780
    JoystickStates* pStates = &m_akJoysticks[iJoystick];
    switch (iAxis) {
    case 1:
        return pStates->m_kCurrent.m_aiAxes[0];
    case 2:
        return pStates->m_kCurrent.m_aiAxes[1];
    case 3:
        return pStates->m_kCurrent.m_aiAxes[2];
    case 4:
        return pStates->m_kCurrent.m_aiAxes[3];
    case 5:
        return pStates->m_kCurrent.m_aiAxes[4];
    case 6:
        return pStates->m_kCurrent.m_aiAxes[5];
    }
    return 0;
}

int InputController::TestJoystickButton(int iJoystick, int iButton, int iTransition) {   // 0x004067f0
    JoystickState* pCurrent = &m_akJoysticks[iJoystick].m_kCurrent;
    JoystickState* pPrevious = &m_akJoysticks[iJoystick].m_kPrevious;
    int iResult = 0;
    switch (iTransition) {
    case KEY_IS_DOWN:
        if (pCurrent->m_aucButtons[iButton] & 0x80) {
            iResult = 1;
        }
        break;
    case KEY_DOWN_THIS_FRAME:
        if (!(pPrevious->m_aucButtons[iButton] & 0x80) && (pCurrent->m_aucButtons[iButton] & 0x80)) {
            iResult = 1;
        }
        break;
    case KEY_UP_THIS_FRAME:
        if (!(pCurrent->m_aucButtons[iButton] & 0x80) && (pPrevious->m_aucButtons[iButton] & 0x80)) {
            iResult = 1;
        }
        break;
    case KEY_TOGGLED_THIS_FRAME:
        if ((pPrevious->m_aucButtons[iButton] ^ pCurrent->m_aucButtons[iButton]) & 0x80) {
            iResult = 1;
        }
        break;
    }
    return iResult;
}

void InputController::FlushKeyboardInput() {   // 0x00406920
    if (m_pKeyboard) {
        DWORD dwItems = INFINITE;
        m_pKeyboard->GetDeviceData(sizeof(DirectInputObjectData8), 0, &dwItems, 0);
    }
}

int InputController::ReadButtonPressed(DWORD* pdwButton) {   // 0x00406950
    if (m_pKeyboard) {
        DWORD dwItems = 1;
        DirectInputObjectData8 kData;
        if (!m_pKeyboard->GetDeviceData(sizeof(kData), &kData, &dwItems, 0) && dwItems) {
            int iResult;
            if (kData.dwData & 0x80) {
                iResult = 1;
            } else {
                iResult = 2;
            }
            *pdwButton = kData.dwOfs;
            return iResult;
        }
    }
    return 0;
}

int InputController::TestMouseButton(int iButton, int iTransition) {   // 0x00406a80
    int iResult = 0;
    if (iButton != MOUSE_WHEEL_UP && iButton != MOUSE_WHEEL_DOWN) {
        if (iButton == 0) {
            if (m_bMouseButtonsSwapped) iButton = 1;
        } else if (iButton == 1) {
            if (m_bMouseButtonsSwapped) iButton = 0;
        }
        switch (iTransition) {
        case KEY_IS_DOWN:
            if (m_kMouse.m_aucButtons[iButton] & 0x80) {
                iResult = 1;
            }
            break;
        case KEY_DOWN_THIS_FRAME:
            if (!(m_kPreviousMouse.m_aucButtons[iButton] & 0x80) && (m_kMouse.m_aucButtons[iButton] & 0x80)) {
                iResult = 1;
            }
            break;
        case KEY_UP_THIS_FRAME:
            if (!(m_kMouse.m_aucButtons[iButton] & 0x80) && (m_kPreviousMouse.m_aucButtons[iButton] & 0x80)) {
                iResult = 1;
            }
            break;
        case KEY_TOGGLED_THIS_FRAME:
            if ((m_kPreviousMouse.m_aucButtons[iButton] ^ m_kMouse.m_aucButtons[iButton]) & 0x80) {
                iResult = 1;
            }
            break;
        case KEY_DOUBLE_CLICKED:
            if (iButton >= 0 && iButton <= 2 && m_abDoubleClicked[iButton]) {
                iResult = 1;
            }
            break;
        }
        return iResult;
    }
    if (iButton == MOUSE_WHEEL_UP) {
        if (m_kMouse.m_lZ > 0) return 1;
    } else {
        if (m_kMouse.m_lZ < 0) return 1;
    }
    return 0;
}

int InputController::TestKey(int iScanCode, int iTransition) {   // 0x00406c30
    int iResult = 0;
    switch (iTransition) {
    case KEY_IS_DOWN:
        if (m_aucKeys[iScanCode] & 0x80) {
            iResult = 1;
        }
        break;
    case KEY_DOWN_THIS_FRAME:
        if (!(m_aucPreviousKeys[iScanCode] & 0x80) && (m_aucKeys[iScanCode] & 0x80)) {
            iResult = 1;
        }
        break;
    case KEY_UP_THIS_FRAME:
        if (!(m_aucKeys[iScanCode] & 0x80) && (m_aucPreviousKeys[iScanCode] & 0x80)) {
            iResult = 1;
        }
        break;
    case KEY_TOGGLED_THIS_FRAME:
        if ((m_aucPreviousKeys[iScanCode] ^ m_aucKeys[iScanCode]) & 0x80) {
            iResult = 1;
        }
        break;
    }
    return iResult;
}
