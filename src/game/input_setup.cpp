// InputController: opening and closing the DirectInput devices.
#include <string.h>
#include <game/input_controller.h>

InputController::InputController(HINSTANCE hInstance, int iFlags) {   // 0x004061d0
    DirectInputDevice8* pDevice;
    m_iGamepadCount = 0;
    m_iFlags = iFlags;
    DirectInput8Create(hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8A, &m_pDirectInput, 0);
    if (GetPrivateProfileInt("General", "Use Joystick", 0, ".\\Morrowind.ini") && (iFlags & USE_GAMEPADS)) {
        m_pDirectInput->EnumDevices(DI8DEVCLASS_ALL, EnumJoystickCallback, this, DIEDFL_ATTACHEDONLY);
    }
    m_pKeyboard = 0;
    if ((iFlags & USE_KEYBOARD) && !m_pDirectInput->CreateDevice(GUID_SysKeyboard, &pDevice, 0)) {
        m_pKeyboard = pDevice;
        if (GetPrivateProfileInt("General", "Background Keyboard", 0, ".\\Morrowind.ini")) {
            m_pKeyboard->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_BACKGROUND | DISCL_NOWINKEY);
        } else {
            m_pKeyboard->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY);
        }
        m_pKeyboard->SetDataFormat(&c_dfDIKeyboard);
        DirectInputPropertyDword kBufferSize;
        kBufferSize.diph.dwSize = sizeof(kBufferSize);
        kBufferSize.diph.dwHeaderSize = sizeof(kBufferSize.diph);
        kBufferSize.diph.dwHow = 0;
        kBufferSize.diph.dwObj = 0;
        kBufferSize.dwData = 32;
        m_pKeyboard->SetProperty(DIPROP_BUFFERSIZE, &kBufferSize.diph);
    }
    m_pMouse = 0;
    // The setting can only be read by changing it.
    m_bMouseButtonsSwapped = SwapMouseButton(FALSE);
    SwapMouseButton(m_bMouseButtonsSwapped);
    m_uiDoubleClickTime = GetDoubleClickTime();
    memset(m_auiLastClickTime, 0, sizeof(m_auiLastClickTime));
    if ((iFlags & USE_MOUSE) && !m_pDirectInput->CreateDevice(GUID_SysMouse, &pDevice, 0)) {
        m_pMouse = pDevice;
        if (iFlags & BACKGROUND_MOUSE) {
            m_pMouse->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_BACKGROUND);
        } else {
            m_pMouse->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_FOREGROUND);
        }
        m_pMouse->SetDataFormat(&c_dfDIMouse2);
    }
    memset(m_akJoysticks, 0, sizeof(m_akJoysticks));
    // The current and the previous state in one go.
    memset(m_aucKeys, 0, sizeof(m_aucKeys) + sizeof(m_aucPreviousKeys));
    memset(&m_kMouse, 0, sizeof(m_kMouse) + sizeof(m_kPreviousMouse));
    m_bWaitingForBinding = false;
    m_bBindingCaptured = false;
    SetDefaultBindings(KEYBOARD_BINDINGS | GAMEPAD_BINDINGS);
}

InputController::~InputController() {   // 0x004063c0
    for (int i = 0; i < m_iGamepadCount; i++) {
        m_appGamepads[i]->Unacquire();
        m_appGamepads[i]->Release();
    }
    if (m_pKeyboard) {
        m_pKeyboard->Unacquire();
        m_pKeyboard->Release();
    }
    if (m_pMouse) {
        m_pMouse->Unacquire();
        m_pMouse->Release();
    }
    m_pDirectInput->Release();
}

void InputController::SetBackgroundMouse(bool bBackground) {   // 0x00406ba0
    if (m_pMouse) {
        DirectInputDevice8* pDevice;
        m_pMouse->Unacquire();
        m_pMouse->Release();
        if (!m_pDirectInput->CreateDevice(GUID_SysMouse, &pDevice, 0)) {
            m_pMouse = pDevice;
            if (bBackground) {
                m_pMouse->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_BACKGROUND);
                m_iFlags |= BACKGROUND_MOUSE;
            } else {
                m_pMouse->SetCooperativeLevel(GetActiveWindow(), DISCL_EXCLUSIVE | DISCL_FOREGROUND);
                m_iFlags &= ~BACKGROUND_MOUSE;
            }
            m_pMouse->SetDataFormat(&c_dfDIMouse2);
        }
    }
}

void InputController::SetUseJoystick(int iUse) {   // 0x004078b0
    if ((char)iUse) {
        m_iFlags |= USE_GAMEPADS;
        m_pDirectInput->EnumDevices(DI8DEVCLASS_ALL, EnumJoystickCallback, this, DIEDFL_ATTACHEDONLY);
    } else {
        for (int i = 0; i < m_iGamepadCount; ++i) {
            m_appGamepads[i]->Unacquire();
            m_appGamepads[i]->Release();
        }
        m_iFlags &= ~USE_GAMEPADS;
        m_iGamepadCount = 0;
        memset(m_akJoysticks, 0, sizeof(m_akJoysticks));
    }
}
