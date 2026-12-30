// The keyboard character tables and the enumeration of the gamepads. Function
// names are working names.
#include <string.h>
#include <windows.h>
#include <game/input_controller.h>

extern "C" const GUID GUID_XAxis;                  // 0x0074b848
extern "C" const GUID GUID_YAxis;                  // 0x0074b838
extern "C" const GUID GUID_ZAxis;                  // 0x0074b828
extern "C" const GUID GUID_RxAxis;                 // 0x0074b818
extern "C" const GUID GUID_RyAxis;                 // 0x0074b808
extern "C" const GUID GUID_RzAxis;                 // 0x0074b7f8

int GetGameLanguage();                             // 0x004678f0: working name

// For each language, the character of every scan code without and with Shift.
struct CharacterTable {
    unsigned char aucNormal[256];
    unsigned char aucShifted[256];
};
extern CharacterTable g_akCharacterTables[3];      // 0x00775148

int InputController::TranslateScanCode(int iScanCode, int iShift) {   // 0x004069b0
    if (iScanCode < 0 || iScanCode > 255) {
        return -1;
    }
    switch (GetGameLanguage()) {
    case 1:
        return iShift ? g_akCharacterTables[2].aucShifted[iScanCode] : g_akCharacterTables[2].aucNormal[iScanCode];
    case 2:
        return iShift ? g_akCharacterTables[1].aucShifted[iScanCode] : g_akCharacterTables[1].aucNormal[iScanCode];
    default:
        return iShift ? g_akCharacterTables[0].aucShifted[iScanCode] : g_akCharacterTables[0].aucNormal[iScanCode];
    }
}

BOOL __stdcall EnumJoystickObjectCallback(const DirectInputObjectInstance* pObject, void* pRef) {   // 0x004071b0
    JoystickObjects* pObjects = (JoystickObjects*)pRef;
    if (!memcmp(&pObject->guidType, &GUID_XAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 1;
    }
    if (!memcmp(&pObject->guidType, &GUID_YAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 2;
    }
    if (!memcmp(&pObject->guidType, &GUID_ZAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 4;
    }
    if (!memcmp(&pObject->guidType, &GUID_RxAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 8;
    }
    if (!memcmp(&pObject->guidType, &GUID_RyAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 16;
    }
    if (!memcmp(&pObject->guidType, &GUID_RzAxis, sizeof(GUID))) {
        pObjects->dwAxes |= 32;
    }
    if (((const BYTE*)&pObject->dwType)[0] & 0xC) {
        pObjects->dwButtons |= 1 << (pObject->dwType >> 8);
    }
    return TRUE;
}

// Opens a gamepad; pRef is the InputController.
BOOL __stdcall EnumJoystickCallback(const DirectInputDeviceInstance* pInfo, void* pRef) {   // 0x00407010
    unsigned char ucType = (unsigned char)pInfo->dwDevType;
    if (ucType != DI8DEVTYPE_JOYSTICK && ucType != DI8DEVTYPE_GAMEPAD) {
        return TRUE;
    }
    InputController* pInput = (InputController*)pRef;
    DirectInputDevice8* pCreated;
    pInput->m_akGamepadInfo[pInput->m_iGamepadCount] = *pInfo;
    pInput->m_pDirectInput->CreateDevice(pInfo->guidInstance, &pCreated, 0);
    DirectInputDevice8* pDevice = pCreated;
    pDevice->SetCooperativeLevel(GetActiveWindow(), DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    pDevice->SetDataFormat(&c_dfDIJoystick);
    memset(&pInput->m_akGamepadCaps[pInput->m_iGamepadCount], 0, sizeof(DirectInputDeviceCaps));
    pInput->m_akGamepadCaps[pInput->m_iGamepadCount].dwSize = sizeof(DirectInputDeviceCaps);
    pDevice->GetCapabilities(&pInput->m_akGamepadCaps[pInput->m_iGamepadCount]);
    pInput->m_akGamepadObjects[pInput->m_iGamepadCount].dwAxes = 0;
    pInput->m_akGamepadObjects[pInput->m_iGamepadCount].dwButtons = 0;
    pDevice->EnumObjects(EnumJoystickObjectCallback, &pInput->m_akGamepadObjects[pInput->m_iGamepadCount], 0);
    pInput->m_appGamepads[pInput->m_iGamepadCount] = pDevice;
    pInput->SetAxisRange(pInput->m_iGamepadCount, -100, 100);
    pInput->SetDeadZone(pInput->m_iGamepadCount, 1000);
    pInput->m_iGamepadCount++;
    return pInput->m_iGamepadCount != InputController::MAX_GAMEPADS;
}
