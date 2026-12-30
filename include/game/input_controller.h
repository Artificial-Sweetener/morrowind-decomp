// TES3::InputController: DirectInput 8 keyboard, mouse and gamepads (MWSE
// layout). Field and function names are working names unless MWSE has them.
#ifndef GAME_INPUT_CONTROLLER_H
#define GAME_INPUT_CONTROLLER_H

#include <windows.h>
#include <mw/common.h>
#include <game/direct_input.h>

// The actions a key can be bound to, in the order of their registry values,
// then three with a fixed key.
enum InputAction {
    ACTION_FORWARD = 0,
    ACTION_BACK = 1,
    ACTION_SLIDE_LEFT = 2,
    ACTION_SLIDE_RIGHT = 3,
    ACTION_USE = 4,
    ACTION_ACTIVATE = 5,
    ACTION_READY_ITEM = 6,
    ACTION_READY_MAGIC = 7,
    ACTION_CROUCH = 8,
    ACTION_RUN = 9,
    ACTION_ALWAYS_RUN = 10,
    ACTION_AUTO_RUN = 11,
    ACTION_JUMP = 12,
    ACTION_NEXT_WEAPON = 13,
    ACTION_PREV_WEAPON = 14,
    ACTION_NEXT_SPELL = 15,
    ACTION_PREV_SPELL = 16,
    ACTION_TOGGLE_POV = 17,
    ACTION_MENU_MODE = 18,
    ACTION_JOURNAL = 19,
    ACTION_REST = 20,
    ACTION_QUICK_MENU = 21,
    ACTION_QUICK_1 = 22,
    ACTION_QUICK_2 = 23,
    ACTION_QUICK_3 = 24,
    ACTION_QUICK_4 = 25,
    ACTION_QUICK_5 = 26,
    ACTION_QUICK_6 = 27,
    ACTION_QUICK_7 = 28,
    ACTION_QUICK_8 = 29,
    ACTION_QUICK_9 = 30,
    ACTION_QUICK_10 = 31,
    ACTION_QUICK_SAVE = 32,
    ACTION_QUICK_LOAD = 33,
    BINDABLE_ACTION_COUNT = 34,

    ACTION_ESCAPE = 34,
    ACTION_CONSOLE = 35,
    ACTION_SCREENSHOT = 36
};

// What the Test functions ask about a key or button.
enum KeyTransition {
    KEY_IS_DOWN = 1,
    KEY_DOWN_THIS_FRAME = 2,
    KEY_UP_THIS_FRAME = 3,
    KEY_TOGGLED_THIS_FRAME = 4,
    KEY_DOUBLE_CLICKED = 5              // mouse buttons only
};

// The device of a binding; the gamepads count up from the last one.
enum InputDevice {
    INPUT_DEVICE_NONE = -1,
    INPUT_DEVICE_KEYBOARD = 0,
    INPUT_DEVICE_MOUSE = 1,
    INPUT_DEVICE_FIRST_GAMEPAD = 2
};

// Codes of the mouse wheel, next to the button numbers.
enum {
    MOUSE_WHEEL_UP = 8,
    MOUSE_WHEEL_DOWN = 9
};

// A gamepad code below 32 is a button. Above that, the low word is 32 plus a
// direction of a hat switch, clockwise from up, and the high word the switch.
enum GamepadCode {
    GAMEPAD_BUTTON_COUNT = 32,
    GAMEPAD_HAT_UP = 32,
    GAMEPAD_HAT_UP_RIGHT = 33,
    GAMEPAD_HAT_RIGHT = 34,
    GAMEPAD_HAT_DOWN_RIGHT = 35,
    GAMEPAD_HAT_DOWN = 36,
    GAMEPAD_HAT_DOWN_LEFT = 37,
    GAMEPAD_HAT_LEFT = 38,
    GAMEPAD_HAT_UP_LEFT = 39
};

// The key or button of a binding.
struct InputCode {
    int m_iCode;        // +0x00: a scan code, a mouse button or a GamepadCode
    int m_iDevice;      // +0x04: an InputDevice
};

// DirectInput's DIMOUSESTATE2.
struct MouseState {
    LONG m_lX;                          // +0x00: movement since the last read
    LONG m_lY;                          // +0x04
    LONG m_lZ;                          // +0x08: the wheel
    unsigned char m_aucButtons[8];      // +0x0C: bit 7 set while held
};

// DirectInput's DIJOYSTATE, and the last two reads of one gamepad.
struct JoystickState {
    int m_aiAxes[6];                    // +0x00: X, Y, Z, then the rotations
    int m_aiSliders[2];                 // +0x18
    DWORD m_adwPov[4];                  // +0x20: hat switches in hundredths of a degree, -1 when centred
    unsigned char m_aucButtons[32];     // +0x30: bit 7 set while held
};
struct JoystickStates {
    JoystickState m_kCurrent;           // +0x00
    JoystickState m_kPrevious;          // +0x50
};

// The axes (bits 0 to 5) and buttons a gamepad has.
struct JoystickObjects {
    DWORD dwAxes;
    DWORD dwButtons;
};

class InputController {
public:
    // m_iFlags: the devices to open, and how.
    enum {
        USE_GAMEPADS = 1,
        USE_MOUSE = 2,
        USE_KEYBOARD = 4,
        BACKGROUND_MOUSE = 8            // keep reading the mouse while the window is inactive
    };
    // SetDefaultBindings' argument.
    enum {
        KEYBOARD_BINDINGS = 1,
        GAMEPAD_BINDINGS = 2
    };
    enum { MAX_GAMEPADS = 8 };

    InputController(HINSTANCE hInstance, int iFlags);   // 0x004061d0
    ~InputController();                          // 0x004063c0
    void SaveBindings();                         // 0x00406430: to the registry
    void LoadBindings();                         // 0x00406510: from the registry
    void ReadState();                            // 0x004065e0: MWSE's readKeyState
    int GetJoystickAxis(int iJoystick, int iAxis);      // 0x00406780: axes count from 1
    int TestJoystickButton(int iJoystick, int iButton, int iTransition);   // 0x004067f0
    void FlushKeyboardInput();                   // 0x00406920
    int ReadButtonPressed(DWORD* pdwButton);     // 0x00406950: 1 pressed, 2 released, 0 nothing
    // The character of a key, in the language of the game; -1 for a scan code that is none.
    int TranslateScanCode(int iScanCode, int iShift);   // 0x004069b0
    int GetMouseMovement(int iAxis);             // 0x00406a50: axes count from 1
    int TestMouseButton(int iButton, int iTransition);   // 0x00406a80
    void SetBackgroundMouse(bool bBackground);   // 0x00406ba0
    int TestKey(int iScanCode, int iTransition);        // 0x00406c30
    void SimulateAction(int iAction);            // 0x00406ce0: marks the first binding's key as held
    int TestBinding(InputCode kCode, int iTransition);   // 0x00406dc0
    int KeybindTest(int iAction, int iTransition);      // 0x00406f40
    const char* GetBindingName(int iAction);     // 0x00407260: for display
    void SetDefaultBindings(char cBindings);     // 0x004073b0
    // Where an action has the given key or button as its first binding, moves the second into its place.
    void PromoteSecondBinding(int iDevice, int iCode);   // 0x00407610
    // Sets an action's two bindings from its registry value; a missing first one leaves that as it is.
    void SetPackedBinding(int iAction, unsigned int uiPacked);   // 0x00407650
    // Binds a key or button to an action: a keyboard or mouse code becomes the first binding, a gamepad one the second.
    void SetBinding(int iAction, int iDevice, int iCode);   // 0x00407720
    // Waits for the next key or button and binds it to iAction (-1: the action of the last call). Returns whether there was one.
    bool CaptureBinding(int iAction);            // 0x00407790
    void SetUseJoystick(int iUse);               // 0x004078b0
    void SetAxisRange(int iGamepad, LONG lMin, LONG lMax);
    void SetDeadZone(int iGamepad, DWORD dwDeadZone);   // in ten-thousandths of the range

    unsigned int IsBackgroundMouseOn() const { return (unsigned int)m_iFlags >> 3 & 1; }   // BACKGROUND_MOUSE as 0 or 1

    int m_iFlags;                                // +0x00
    DirectInput8* m_pDirectInput;                // +0x04
    DirectInputDevice8* m_appGamepads[MAX_GAMEPADS];   // +0x08
    DirectInputDevice8* m_pKeyboard;             // +0x28
    DirectInputDevice8* m_pMouse;                // +0x2C
    JoystickStates m_akJoysticks[MAX_GAMEPADS];  // +0x30
    DirectInputDeviceInstance m_akGamepadInfo[MAX_GAMEPADS];   // +0x530
    DirectInputDeviceCaps m_akGamepadCaps[MAX_GAMEPADS];       // +0x1750
    JoystickObjects m_akGamepadObjects[MAX_GAMEPADS];          // +0x18B0
    int m_iGamepadCount;                         // +0x18F0
    unsigned char m_aucKeys[256];                // +0x18F4: keyboard state, bit 7 set while held
    unsigned char m_aucPreviousKeys[256];        // +0x19F4
    MouseState m_kMouse;                         // +0x1AF4
    MouseState m_kPreviousMouse;                 // +0x1B08
    BOOL m_bMouseButtonsSwapped;                 // +0x1B1C: the Windows setting
    unsigned int m_uiDoubleClickTime;            // +0x1B20: the Windows setting, in milliseconds
    bool m_abDoubleClicked[3];                   // +0x1B24
    unsigned int m_auiLastClickTime[3];          // +0x1B28
    int m_iActionToBind;                         // +0x1B34
    bool m_bWaitingForBinding;                   // +0x1B38
    bool m_bBindingCaptured;                     // +0x1B39
    InputCode m_akBindings[BINDABLE_ACTION_COUNT][2];   // +0x1B3C: keyboard or mouse, then gamepad
};
MW_ASSERT_OFFSET(InputController, m_pKeyboard, 0x28);
MW_ASSERT_OFFSET(InputController, m_iGamepadCount, 0x18F0);
MW_ASSERT_OFFSET(InputController, m_akBindings, 0x1B3C);

inline void InputController::SetAxisRange(int iGamepad, LONG lMin, LONG lMax) {
    DirectInputPropertyRange kRange;
    kRange.diph.dwSize = sizeof(kRange);
    kRange.diph.dwHeaderSize = sizeof(kRange.diph);
    kRange.diph.dwHow = 0;
    kRange.diph.dwObj = 0;
    kRange.lMin = lMin;
    kRange.lMax = lMax;
    m_appGamepads[iGamepad]->SetProperty(DIPROP_RANGE, &kRange.diph);
}

inline void InputController::SetDeadZone(int iGamepad, DWORD dwDeadZone) {
    DirectInputPropertyDword kDeadZone;
    kDeadZone.diph.dwSize = sizeof(kDeadZone);
    kDeadZone.diph.dwHeaderSize = sizeof(kDeadZone.diph);
    kDeadZone.diph.dwHow = 0;
    kDeadZone.diph.dwObj = 0;
    kDeadZone.dwData = dwDeadZone;
    m_appGamepads[iGamepad]->SetProperty(DIPROP_DEADZONE, &kDeadZone.diph);
}

BOOL __stdcall EnumJoystickCallback(const DirectInputDeviceInstance* pInfo, void* pRef);   // 0x00407010

#endif // GAME_INPUT_CONTROLLER_H
