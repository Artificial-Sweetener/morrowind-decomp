// The parts of DirectInput 8 the game uses. VC6's SDK predates DirectInput 8,
// so the types are declared here under Microsoft's names for the constants and
// methods; the structs have the documented layouts.
#ifndef GAME_DIRECT_INPUT_H
#define GAME_DIRECT_INPUT_H

#include <windows.h>
#include <mw/common.h>

// Keyboard scan codes (DIK_...).
enum ScanCode {
    DIK_ESCAPE = 0x01,
    DIK_1 = 0x02,
    DIK_2 = 0x03,
    DIK_3 = 0x04,
    DIK_4 = 0x05,
    DIK_5 = 0x06,
    DIK_6 = 0x07,
    DIK_7 = 0x08,
    DIK_8 = 0x09,
    DIK_9 = 0x0A,
    DIK_0 = 0x0B,
    DIK_MINUS = 0x0C,
    DIK_EQUALS = 0x0D,
    DIK_TAB = 0x0F,
    DIK_Q = 0x10,
    DIK_W = 0x11,
    DIK_E = 0x12,
    DIK_R = 0x13,
    DIK_T = 0x14,
    DIK_LBRACKET = 0x1A,
    DIK_RBRACKET = 0x1B,
    DIK_LCONTROL = 0x1D,
    DIK_A = 0x1E,
    DIK_S = 0x1F,
    DIK_D = 0x20,
    DIK_F = 0x21,
    DIK_J = 0x24,
    DIK_GRAVE = 0x29,
    DIK_LSHIFT = 0x2A,
    DIK_RSHIFT = 0x36,
    DIK_LMENU = 0x38,           // left Alt
    DIK_SPACE = 0x39,
    DIK_CAPITAL = 0x3A,         // Caps Lock
    DIK_F1 = 0x3B,
    DIK_F5 = 0x3F,
    DIK_F9 = 0x43,
    DIK_RCONTROL = 0x9D,
    DIK_SYSRQ = 0xB7,           // Print Screen
    DIK_RMENU = 0xB8,           // right Alt
    DIK_HOME = 0xC7,
    DIK_UP = 0xC8,
    DIK_LEFT = 0xCB,
    DIK_RIGHT = 0xCD,
    DIK_END = 0xCF,
    DIK_DOWN = 0xD0,
    DIK_DELETE = 0xD3
};

// SetCooperativeLevel's flags.
enum {
    DISCL_EXCLUSIVE = 0x01,
    DISCL_NONEXCLUSIVE = 0x02,
    DISCL_FOREGROUND = 0x04,
    DISCL_BACKGROUND = 0x08,
    DISCL_NOWINKEY = 0x10
};

enum {
    DIRECTINPUT_VERSION = 0x0800,
    DIEDFL_ATTACHEDONLY = 1,
    DI8DEVCLASS_ALL = 0,
    DI8DEVTYPE_JOYSTICK = 0x14,
    DI8DEVTYPE_GAMEPAD = 0x15
};

// The predefined properties are small numbers passed as GUID references.
#define DIPROP_BUFFERSIZE (*(const GUID*)1)
#define DIPROP_RANGE (*(const GUID*)4)
#define DIPROP_DEADZONE (*(const GUID*)5)

// DIDEVICEOBJECTDATA.
struct DirectInputObjectData8 {
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwTimeStamp;
    DWORD dwSequence;
    UINT_PTR uAppData;
};

// DIPROPHEADER, DIPROPDWORD and DIPROPRANGE.
struct DirectInputPropertyHeader {
    DWORD dwSize;
    DWORD dwHeaderSize;
    DWORD dwObj;
    DWORD dwHow;
};
struct DirectInputPropertyDword {
    DirectInputPropertyHeader diph;
    DWORD dwData;
};
struct DirectInputPropertyRange {
    DirectInputPropertyHeader diph;
    LONG lMin;
    LONG lMax;
};

// DIDEVICEINSTANCEA.
struct DirectInputDeviceInstance {
    DWORD dwSize;                       // +0x000
    GUID guidInstance;                  // +0x004
    GUID guidProduct;                   // +0x014
    DWORD dwDevType;                    // +0x024: the type is the low byte
    char acInstanceName[MAX_PATH];      // +0x028
    char acProductName[MAX_PATH];       // +0x12C
    GUID guidFFDriver;                  // +0x230
    WORD wUsagePage;                    // +0x240
    WORD wUsage;                        // +0x242
};
MW_ASSERT_SIZE(DirectInputDeviceInstance, 0x244);

// DIDEVICEOBJECTINSTANCEA, up to dwType.
struct DirectInputObjectInstance {
    DWORD dwSize;                       // +0x00
    GUID guidType;                      // +0x04
    DWORD dwOfs;                        // +0x14
    DWORD dwType;                       // +0x18: bits 2 and 3 buttons, bits 8 up the number
};

// DIDEVCAPS.
struct DirectInputDeviceCaps {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwDevType;
    DWORD dwAxes;
    DWORD dwButtons;
    DWORD dwPOVs;
    DWORD dwFFSamplePeriod;
    DWORD dwFFMinTimeResolution;
    DWORD dwFirmwareRevision;
    DWORD dwHardwareRevision;
    DWORD dwFFDriverVersion;
};
MW_ASSERT_SIZE(DirectInputDeviceCaps, 0x2C);

// DIDATAFORMAT; the three standard ones come from dinput8.lib.
struct DirectInputDataFormat {
    DWORD dwSize;
    DWORD dwObjSize;
    DWORD dwFlags;
    DWORD dwDataSize;
    DWORD dwNumObjs;
    void* rgodf;
};
extern "C" const DirectInputDataFormat c_dfDIKeyboard;   // 0x0074b8b0
extern "C" const DirectInputDataFormat c_dfDIMouse2;     // 0x0074b898
extern "C" const DirectInputDataFormat c_dfDIJoystick;   // 0x0074b8c8
extern "C" const GUID GUID_SysKeyboard;                  // 0x0074b7a8
extern "C" const GUID GUID_SysMouse;                     // 0x0074b7b8
extern "C" const GUID IID_IDirectInput8A;                // 0x0074b858

// IDirectInputDevice8A, up to Poll.
class DirectInputDevice8 {
public:
    virtual HRESULT __stdcall QueryInterface(REFIID riid, void** ppvObject);   // 0x00
    virtual ULONG __stdcall AddRef();                                         // 0x04
    virtual ULONG __stdcall Release();                                        // 0x08
    virtual HRESULT __stdcall GetCapabilities(DirectInputDeviceCaps* pCaps);  // 0x0C
    virtual HRESULT __stdcall EnumObjects(BOOL (__stdcall* pfnCallback)(const DirectInputObjectInstance*, void*), void* pRef, DWORD dwFlags);   // 0x10
    virtual HRESULT __stdcall GetProperty(REFGUID rguidProp, DirectInputPropertyHeader* pHeader);   // 0x14
    virtual HRESULT __stdcall SetProperty(REFGUID rguidProp, const DirectInputPropertyHeader* pHeader);   // 0x18
    virtual HRESULT __stdcall Acquire();                                      // 0x1C
    virtual HRESULT __stdcall Unacquire();                                    // 0x20
    virtual HRESULT __stdcall GetDeviceState(DWORD cbData, void* pvData);     // 0x24
    virtual HRESULT __stdcall GetDeviceData(DWORD cbObjectData, DirectInputObjectData8* rgdod, DWORD* pdwInOut, DWORD dwFlags);   // 0x28
    virtual HRESULT __stdcall SetDataFormat(const DirectInputDataFormat* pFormat);   // 0x2C
    virtual HRESULT __stdcall SetEventNotification(HANDLE hEvent);            // 0x30
    virtual HRESULT __stdcall SetCooperativeLevel(HWND hWnd, DWORD dwFlags);  // 0x34
    virtual HRESULT __stdcall GetObjectInfo(void* pInstance, DWORD dwObj, DWORD dwHow);   // 0x38
    virtual HRESULT __stdcall GetDeviceInfo(DirectInputDeviceInstance* pInstance);   // 0x3C
    virtual HRESULT __stdcall RunControlPanel(HWND hWndOwner, DWORD dwFlags);   // 0x40
    virtual HRESULT __stdcall Initialize(HINSTANCE hInstance, DWORD dwVersion, REFGUID rguid);   // 0x44
    virtual HRESULT __stdcall CreateEffect(REFGUID rguid, const void* pEffect, void** ppEffect, void* pOuter);   // 0x48
    virtual HRESULT __stdcall EnumEffects(void* pCallback, void* pRef, DWORD dwEffType);   // 0x4C
    virtual HRESULT __stdcall GetEffectInfo(void* pInfo, REFGUID rguid);      // 0x50
    virtual HRESULT __stdcall GetForceFeedbackState(DWORD* pdwOut);           // 0x54
    virtual HRESULT __stdcall SendForceFeedbackCommand(DWORD dwFlags);        // 0x58
    virtual HRESULT __stdcall EnumCreatedEffectObjects(void* pCallback, void* pRef, DWORD dwFlags);   // 0x5C
    virtual HRESULT __stdcall Escape(void* pEscape);                          // 0x60
    virtual HRESULT __stdcall Poll();                                         // 0x64
};

// IDirectInput8A, up to EnumDevices.
class DirectInput8 {
public:
    virtual HRESULT __stdcall QueryInterface(REFIID riid, void** ppvObject);   // 0x00
    virtual ULONG __stdcall AddRef();                                         // 0x04
    virtual ULONG __stdcall Release();                                        // 0x08
    virtual HRESULT __stdcall CreateDevice(REFGUID rguid, DirectInputDevice8** ppDevice, void* pOuter);   // 0x0C
    virtual HRESULT __stdcall EnumDevices(DWORD dwType, BOOL (__stdcall* pfnCallback)(const DirectInputDeviceInstance*, void*), void* pRef, DWORD dwFlags);   // 0x10
};

extern "C" HRESULT __stdcall DirectInput8Create(HINSTANCE hInstance, DWORD dwVersion, REFIID riid, DirectInput8** ppOut, void* pOuter);   // 0x00667350

#endif // GAME_DIRECT_INPUT_H
