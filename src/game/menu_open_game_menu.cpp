// The answer to the message shown when the player dies.
#include <game/data_handler.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

// Opens or closes the menus after a change of menu mode. Working name.
void UI_UpdateMenuMode();                       // 0x00594d80
int UI_GetMessageBoxButton();                             // 0x005f2160
bool __stdcall LoadGameInGame(const char* pcPath);          // 0x004c4800

// NOT MATCHING YET (0x005fb5c0): the right size, 16 bytes different: from the last
// saved game on, the original uses ecx, eax, edx, eax, ecx where ours uses edx, eax,
// eax, ecx, edx. Tried: accessors and helpers for every pointer in case 0, loading
// the game as an inline function, either case first, the SP5 compiler, the test the
// other way round, and other compiler flags.
//
// 0 loads the last saved game; 1, or no game to load, opens the game menu.
bool UI_OnDeathMessageAnswer() {
    UI_RequestMenuModeOn(g_idMenuOptions);
    g_pWorldController->m_bFlagEventMenuModeOff = false;
    g_pWorldController->m_bFlagEventMenuModeOn = true;
    g_pWorldController->m_bFlagMenuMode = false;
    UI_UpdateMenuMode();
    switch (UI_GetMessageBoxButton()) {
    case 0: {
        TES3File* pFile = g_pDataHandler->m_pNonDynamicData->m_pLastLoadedOrSavedGame;
        if (!pFile || !LoadGameInGame(pFile->m_szFileName)) {
            UI_OpenGameMenu(0);
        } else {
            g_pWorldController->m_bFlagUnknownD7 = true;
            g_pWorldController->m_pMenuController->m_bUnknown3A = true;
        }
        break;
    }
    case 1:
        UI_OpenGameMenu(0);
        break;
    }
    return false;
}
