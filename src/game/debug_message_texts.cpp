// The words on the game's own message boxes.
#include <string.h>
#include <windows.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/world_controller.h>

int GetGameLanguage();                          // 0x004678f0: working name

extern char g_acProgramFlowText[260];           // 0x007c8b7c: the "Yes" button
extern char g_acProgrammerText[260];            // 0x007c8e58: the "No" button
extern char g_acWarningText[260];               // 0x007c8d14: "Continue running executable?"

// Loads the texts once: from the game settings in the English game, else from
// Morrowind.ini. Working name.
void LoadMessageTexts() {                       // 0x00476cf0
    if (g_acProgramFlowText[0]) return;
    if (GetGameLanguage() == 0 && g_pWorldController && g_pDataHandler) {
        strncpy(g_acProgramFlowText, (const char*)g_pWorldController->GetGameSettingValue(GMST_sYes), sizeof(g_acProgramFlowText));
        strncpy(g_acProgrammerText, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNo), sizeof(g_acProgrammerText));
        strncpy(g_acWarningText, "Continue running executable?", sizeof(g_acWarningText));
    } else {
        GetPrivateProfileStringA("GeneralWarnings", "Yes", "Yes", g_acProgramFlowText, sizeof(g_acProgramFlowText), ".\\Morrowind.ini");
        GetPrivateProfileStringA("GeneralWarnings", "No", "No", g_acProgrammerText, sizeof(g_acProgrammerText), ".\\Morrowind.ini");
        GetPrivateProfileStringA("GeneralWarnings", "Continue", "Continue running executable?", g_acWarningText, sizeof(g_acWarningText), ".\\Morrowind.ini");
    }
}
