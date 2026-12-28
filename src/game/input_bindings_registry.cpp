// InputController: the key bindings in the registry. Each action has a value
// named after it, with the two bindings packed into its four bytes: the first
// one's device and code, then the second one's, each plus one (0: none).
#include <game/game.h>
#include <game/input_controller.h>

extern Game* g_pGame;                            // 0x007c6cdc

// The value names, by InputAction.
extern const char* g_apcActionNames[BINDABLE_ACTION_COUNT];   // 0x00775768

enum { CONTROLS_VERSION = 100 };

static inline unsigned int PackBindings(InputCode kFirst, InputCode kSecond) {
    unsigned int uiPacked = 0;
    if (kFirst.m_iDevice >= 0) uiPacked = kFirst.m_iDevice + 1;
    uiPacked <<= 8;
    if (kFirst.m_iCode >= 0) uiPacked += kFirst.m_iCode + 1;
    uiPacked <<= 8;
    if (kSecond.m_iDevice >= 0) uiPacked += kSecond.m_iDevice + 1;
    uiPacked <<= 8;
    if (kSecond.m_iCode >= 0) uiPacked += kSecond.m_iCode + 1;
    return uiPacked;
}

void InputController::SaveBindings() {   // 0x00406430
    const char* pcKey = g_pGame->m_pcRegistryKey;
    HKEY hKey;
    DWORD dwDisposition;
    if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, pcKey, 0, 0, 0, KEY_ALL_ACCESS, 0, &hKey, &dwDisposition) == ERROR_SUCCESS) {
        DWORD dwVersion = CONTROLS_VERSION;
        RegSetValueEx(hKey, "Controls Version", 0, REG_DWORD, (const BYTE*)&dwVersion, sizeof(dwVersion));
        for (int i = 0; i < BINDABLE_ACTION_COUNT; i++) {
            InputCode kFirst = m_akBindings[i][0];
            InputCode kSecond = m_akBindings[i][1];
            unsigned int uiPacked = PackBindings(kFirst, kSecond);
            RegSetValueEx(hKey, g_apcActionNames[i], 0, REG_DWORD, (const BYTE*)&uiPacked, sizeof(uiPacked));
        }
        RegCloseKey(hKey);
    }
}

void InputController::LoadBindings() {   // 0x00406510
    const char* pcKey = g_pGame->m_pcRegistryKey;
    HKEY hKey;
    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, pcKey, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS) {
        DWORD dwVersion;
        DWORD dwSize = sizeof(dwVersion);
        RegQueryValueEx(hKey, "Controls Version", 0, 0, (BYTE*)&dwVersion, &dwSize);
        if (dwVersion != CONTROLS_VERSION) {
            RegCloseKey(hKey);
            return;
        }
        for (int i = 0; i < BINDABLE_ACTION_COUNT; i++) {
            unsigned int uiPacked;
            dwSize = sizeof(uiPacked);
            if (RegQueryValueEx(hKey, g_apcActionNames[i], 0, 0, (BYTE*)&uiPacked, &dwSize) == ERROR_SUCCESS) {
                SetPackedBinding(i, uiPacked);
            }
        }
        RegCloseKey(hKey);
    }
}
