// The answer to the message shown when the player dies.
#include <game/data_handler.h>
#include <game/data_loader.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

// Opens or closes the menus after a change of menu mode. Working name.
void UI_UpdateMenuMode();                       // 0x00594d80
int UI_GetMessageBoxButton();                             // 0x005f2160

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
        if (!pFile || !((DataLoader*)g_pDataHandler->m_pNonDynamicData)->LoadGameInGame(pFile->m_szFileName)) {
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
