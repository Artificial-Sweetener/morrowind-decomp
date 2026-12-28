// InputController: what the key bindings mean, and their defaults.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <game/input_controller.h>
#include <game/game_setting_ids.h>
#include <game/string_buffer.h>
#include <game/util.h>
#include <game/world_controller.h>

// The directions of a hat switch, clockwise from up: "U", "UR"...
extern const char* g_apcHatDirectionNames[8];    // 0x00775748

void InputController::SimulateAction(int iAction) {   // 0x00406ce0
    if (iAction >= ACTION_TOGGLE_POV) return;
    switch (m_akBindings[iAction][0].m_iDevice) {
    case INPUT_DEVICE_NONE:
        return;
    case INPUT_DEVICE_KEYBOARD:
        m_aucKeys[m_akBindings[iAction][0].m_iCode] |= 0x80;
        return;
    case INPUT_DEVICE_MOUSE:
        m_kMouse.m_aucButtons[m_akBindings[iAction][0].m_iCode] |= 0x80;
        return;
    default:
        InputCode* pCode = &m_akBindings[iAction][0];
        if (pCode->m_iCode < GAMEPAD_BUTTON_COUNT) {
            m_akJoysticks[0].m_kCurrent.m_aucButtons[pCode->m_iCode] |= 0x80;
        } else {
            DWORD* pdwPov = &m_akJoysticks[0].m_kCurrent.m_adwPov[HIWORD(pCode->m_iCode)];
            int iHeld = *pdwPov;
            int iAngle = (LOWORD(pCode->m_iCode) - GAMEPAD_HAT_UP) * 4500;
            // Another direction is held: point halfway between the two.
            if (iHeld != -1) {
                int iDifference = iHeld - iAngle;
                if (abs(iDifference) == 9000) {
                    iAngle += (int)(iDifference * 0.5f);
                } else if (abs(iDifference) == 27000) {
                    iAngle = 31500;
                }
            }
            *pdwPov = iAngle;
        }
    }
}

int InputController::TestBinding(InputCode kCode, int iTransition) {   // 0x00406dc0
    switch (kCode.m_iDevice) {
    default:
        if (kCode.m_iDevice - INPUT_DEVICE_FIRST_GAMEPAD < m_iGamepadCount) {
            if (kCode.m_iCode < GAMEPAD_BUTTON_COUNT) {
                return TestJoystickButton(kCode.m_iDevice - INPUT_DEVICE_FIRST_GAMEPAD, kCode.m_iCode, iTransition);
            }
            // The transition is ignored: a hat switch only tells where it points.
            int iPov = m_akJoysticks[kCode.m_iDevice - INPUT_DEVICE_FIRST_GAMEPAD].m_kCurrent.m_adwPov[HIWORD(kCode.m_iCode)];
            int iDirection = LOWORD(iPov) == 0xFFFF ? -1 : iPov / 4500 + GAMEPAD_HAT_UP;
            int iWanted = LOWORD(kCode.m_iCode);
            if (iDirection == iWanted) {
                return 1;
            } else {
                // A diagonal also counts as the directions beside it.
                switch (iDirection) {
                case GAMEPAD_HAT_UP_LEFT:
                    if (iWanted == GAMEPAD_HAT_UP || iWanted == GAMEPAD_HAT_LEFT) return 1;
                    break;
                case GAMEPAD_HAT_UP_RIGHT:
                    if (iWanted == GAMEPAD_HAT_UP || iWanted == GAMEPAD_HAT_RIGHT) return 1;
                    break;
                case GAMEPAD_HAT_DOWN_LEFT:
                    if (iWanted == GAMEPAD_HAT_DOWN || iWanted == GAMEPAD_HAT_LEFT) return 1;
                    break;
                case GAMEPAD_HAT_DOWN_RIGHT:
                    if (iWanted == GAMEPAD_HAT_DOWN || iWanted == GAMEPAD_HAT_RIGHT) return 1;
                    break;
                }
            }
        }
        break;
    case INPUT_DEVICE_MOUSE:
        return TestMouseButton(kCode.m_iCode, iTransition);
    case INPUT_DEVICE_KEYBOARD:
        // Alt+Tab is not a press of Tab.
        if (kCode.m_iCode == DIK_TAB && (TestKey(DIK_LMENU, KEY_IS_DOWN) || TestKey(DIK_RMENU, KEY_IS_DOWN))) return 0;
        return TestKey(kCode.m_iCode, iTransition);
    case INPUT_DEVICE_NONE:
        break;
    }
    return 0;
}

// One byte of a packed binding, or -1 when it is 0 or not below uiLimit.
static inline int UnpackByte(unsigned int uiByte, unsigned int uiLimit) {
    return uiByte > 0 && uiByte < uiLimit ? uiByte - 1 : -1;
}

void InputController::SetPackedBinding(int iAction, unsigned int uiPacked) {   // 0x00407650
    InputCode kFirst;
    InputCode kSecond;
    kSecond.m_iCode = UnpackByte(uiPacked & 0xFF, 0xFF);
    kSecond.m_iDevice = UnpackByte((uiPacked >> 8) & 0xFF, 10);
    kFirst.m_iCode = UnpackByte((uiPacked >> 16) & 0xFF, 0xFF);
    kFirst.m_iDevice = UnpackByte(uiPacked >> 24, 10);
    m_akBindings[iAction][0] = kFirst.m_iCode == -1 ? m_akBindings[iAction][0] : kFirst;
    m_akBindings[iAction][1] = kSecond.m_iCode == -1 ? m_akBindings[iAction][1] : kSecond;
}

const char* InputController::GetBindingName(int iAction) {   // 0x00407260
    char* pcName = g_kThreadSafeStringBuffer.GetSecondary();
    if (m_akBindings[iAction][0].m_iDevice == INPUT_DEVICE_NONE) return "n/a";
    int iBinding = m_iGamepadCount != 0;
    switch (m_akBindings[iAction][iBinding].m_iDevice) {
    default:
        if (m_akBindings[iAction][iBinding].m_iCode < GAMEPAD_BUTTON_COUNT) {
            sprintf(pcName, "%s %d", g_pWorldController->GetGameSettingValue(GMST_sJoystickShort), m_akBindings[iAction][iBinding].m_iCode);
        } else {
            sprintf(pcName, "%s %d %s", g_pWorldController->GetGameSettingValue(GMST_sJoystickHatShort),
                HIWORD(m_akBindings[iAction][iBinding].m_iCode), g_apcHatDirectionNames[LOWORD(m_akBindings[iAction][iBinding].m_iCode) - GAMEPAD_HAT_UP]);
        }
        break;
    case INPUT_DEVICE_MOUSE:
        if (m_akBindings[iAction][iBinding].m_iCode == MOUSE_WHEEL_UP) {
            sprintf(pcName, "%s", g_pWorldController->GetGameSettingValue(GMST_sMouseWheelUpShort));
        } else if (m_akBindings[iAction][iBinding].m_iCode == MOUSE_WHEEL_DOWN) {
            sprintf(pcName, "%s", g_pWorldController->GetGameSettingValue(GMST_sMouseWheelDownShort));
        } else {
            sprintf(pcName, "%s %d", g_pWorldController->GetGameSettingValue(GMST_sMouse), m_akBindings[iAction][iBinding].m_iCode);
        }
        break;
    case INPUT_DEVICE_KEYBOARD:
        sprintf(pcName, "%s", g_pWorldController->GetGameSettingValue(GMST_sKeyName_00 + m_akBindings[iAction][iBinding].m_iCode));
        break;
    case INPUT_DEVICE_NONE:
        sprintf(pcName, g_szEmptyString);
        break;
    }
    return pcName;
}

void InputController::SetDefaultBindings(char cBindings) {   // 0x004073b0
    for (int i = 0; i < BINDABLE_ACTION_COUNT; i++) {
        if (cBindings & KEYBOARD_BINDINGS) {
            m_akBindings[i][0].m_iCode = 0;
            m_akBindings[i][0].m_iDevice = INPUT_DEVICE_KEYBOARD;
        }
        if (cBindings & GAMEPAD_BINDINGS) {
            m_akBindings[i][1].m_iCode = -1;
            m_akBindings[i][1].m_iDevice = INPUT_DEVICE_NONE;
        }
    }
    if (cBindings & KEYBOARD_BINDINGS) {
        m_akBindings[ACTION_FORWARD][0].m_iCode = DIK_W;
        m_akBindings[ACTION_BACK][0].m_iCode = DIK_S;
        m_akBindings[ACTION_SLIDE_LEFT][0].m_iCode = DIK_A;
        m_akBindings[ACTION_SLIDE_RIGHT][0].m_iCode = DIK_D;
        m_akBindings[ACTION_ACTIVATE][0].m_iCode = DIK_SPACE;
        m_akBindings[ACTION_READY_ITEM][0].m_iCode = DIK_F;
        m_akBindings[ACTION_READY_MAGIC][0].m_iCode = DIK_R;
        m_akBindings[ACTION_CROUCH][0].m_iCode = DIK_LCONTROL;
        m_akBindings[ACTION_RUN][0].m_iCode = DIK_LSHIFT;
        m_akBindings[ACTION_ALWAYS_RUN][0].m_iCode = DIK_CAPITAL;
        m_akBindings[ACTION_AUTO_RUN][0].m_iCode = DIK_Q;
        m_akBindings[ACTION_JUMP][0].m_iCode = DIK_E;
        m_akBindings[ACTION_NEXT_WEAPON][0].m_iCode = DIK_RBRACKET;
        m_akBindings[ACTION_PREV_WEAPON][0].m_iCode = DIK_LBRACKET;
        m_akBindings[ACTION_NEXT_SPELL][0].m_iCode = DIK_EQUALS;
        m_akBindings[ACTION_PREV_SPELL][0].m_iCode = DIK_MINUS;
        m_akBindings[ACTION_TOGGLE_POV][0].m_iCode = DIK_TAB;
        m_akBindings[ACTION_JOURNAL][0].m_iCode = DIK_J;
        m_akBindings[ACTION_REST][0].m_iCode = DIK_T;
        m_akBindings[ACTION_QUICK_MENU][0].m_iCode = DIK_F1;
        m_akBindings[ACTION_QUICK_1][0].m_iCode = DIK_1;
        m_akBindings[ACTION_QUICK_2][0].m_iCode = DIK_2;
        m_akBindings[ACTION_QUICK_3][0].m_iCode = DIK_3;
        m_akBindings[ACTION_QUICK_4][0].m_iCode = DIK_4;
        m_akBindings[ACTION_QUICK_5][0].m_iCode = DIK_5;
        m_akBindings[ACTION_QUICK_6][0].m_iCode = DIK_6;
        m_akBindings[ACTION_QUICK_7][0].m_iCode = DIK_7;
        m_akBindings[ACTION_QUICK_8][0].m_iCode = DIK_8;
        m_akBindings[ACTION_QUICK_9][0].m_iCode = DIK_9;
        m_akBindings[ACTION_QUICK_10][0].m_iCode = DIK_0;
        m_akBindings[ACTION_QUICK_SAVE][0].m_iCode = DIK_F5;
        m_akBindings[ACTION_QUICK_LOAD][0].m_iCode = DIK_F9;
        m_akBindings[ACTION_USE][0].m_iCode = 0;
        m_akBindings[ACTION_USE][0].m_iDevice = INPUT_DEVICE_MOUSE;
        m_akBindings[ACTION_MENU_MODE][0].m_iCode = 1;
        m_akBindings[ACTION_MENU_MODE][0].m_iDevice = INPUT_DEVICE_MOUSE;
    }
    if (cBindings & GAMEPAD_BINDINGS) {
        m_akBindings[ACTION_ACTIVATE][1].m_iCode = 0;
        m_akBindings[ACTION_ACTIVATE][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_USE][1].m_iCode = 1;
        m_akBindings[ACTION_USE][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_READY_ITEM][1].m_iCode = 2;
        m_akBindings[ACTION_READY_ITEM][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_READY_MAGIC][1].m_iCode = 3;
        m_akBindings[ACTION_READY_MAGIC][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_CROUCH][1].m_iCode = 4;
        m_akBindings[ACTION_CROUCH][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_RUN][1].m_iCode = 5;
        m_akBindings[ACTION_RUN][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_JUMP][1].m_iCode = 6;
        m_akBindings[ACTION_JUMP][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_JOURNAL][1].m_iCode = 7;
        m_akBindings[ACTION_JOURNAL][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_REST][1].m_iCode = 8;
        m_akBindings[ACTION_REST][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
        m_akBindings[ACTION_TOGGLE_POV][1].m_iCode = 9;
        m_akBindings[ACTION_TOGGLE_POV][1].m_iDevice = INPUT_DEVICE_FIRST_GAMEPAD;
    }
}
