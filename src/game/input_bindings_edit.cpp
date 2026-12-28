// InputController: editing the key bindings.
#include <game/input_controller.h>

void DebugTrace(const char* pcFormat, ...);      // 0x006e9a00

void InputController::PromoteSecondBinding(int iDevice, int iCode) {
    for (int i = 0; i < BINDABLE_ACTION_COUNT; i++) {
        if (m_akBindings[i][0].m_iCode == iCode && m_akBindings[i][0].m_iDevice == iDevice) {
            m_akBindings[i][0].m_iCode = m_akBindings[i][1].m_iCode;
            m_akBindings[i][0].m_iDevice = m_akBindings[i][1].m_iDevice;
            m_akBindings[i][1].m_iDevice = INPUT_DEVICE_NONE;
            m_akBindings[i][1].m_iCode = -1;
        }
    }
}

void InputController::SetBinding(int iAction, int iDevice, int iCode) {
    if (iDevice == INPUT_DEVICE_KEYBOARD && (iCode == DIK_SYSRQ || iCode == DIK_ESCAPE || iCode == DIK_GRAVE)) return;
    PromoteSecondBinding(iDevice, iCode);
    if (iDevice <= INPUT_DEVICE_MOUSE) {
        m_akBindings[iAction][0].m_iDevice = iDevice;
        m_akBindings[iAction][0].m_iCode = iCode;
    } else {
        m_akBindings[iAction][1].m_iDevice = iDevice;
        m_akBindings[iAction][1].m_iCode = iCode;
    }
}

bool InputController::CaptureBinding(int iAction) {
    if (iAction != -1) m_iActionToBind = iAction;
    if (m_pKeyboard) {
        DWORD dwCount = 1;
        DirectInputObjectData8 kData;
        if (!m_pKeyboard->GetDeviceData(sizeof(kData), &kData, &dwCount, 0) && dwCount && kData.dwOfs) {
            int iScanCode = kData.dwOfs;
            DebugTrace("device = Keyboard, input = %d", iScanCode);
            SetBinding(m_iActionToBind, INPUT_DEVICE_KEYBOARD, iScanCode);
            m_bBindingCaptured = true;
            m_bWaitingForBinding = false;
            return true;
        }
    }
    for (int i = 1; i <= 3; i++) {
        if (TestMouseButton(i, KEY_DOWN_THIS_FRAME)) {
            DebugTrace("device = mouse, input = %d", i);
            SetBinding(m_iActionToBind, INPUT_DEVICE_MOUSE, i);
            m_bBindingCaptured = true;
            m_bWaitingForBinding = false;
            return true;
        }
    }
    m_bBindingCaptured = false;
    m_bWaitingForBinding = true;
    return false;
}

int InputController::GetMouseMovement(int iAxis) {
    switch (iAxis) {
    case 1: return m_kMouse.m_lX;
    case 2: return m_kMouse.m_lY;
    case 3: return m_kMouse.m_lZ;
    }
    return 0;
}
