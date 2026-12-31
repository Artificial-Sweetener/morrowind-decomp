// Playing the credits movie from a menu.
#include <windows.h>
#include <stdio.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/load_screen_manager.h>
#include <game/movie_player.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern bool g_bCreditsReturnToMainMenu;    // 0x007d5005: working name

// The movie player's slot 7; only this far is known.
class MovieSoundPlayer : public MoviePlayer {
public:
    virtual void VirtualSlot18();
    virtual void SetSoundEnabled(bool bEnabled);   // 0x1C: working name
};

struct LoadScreenMovie {
    void* m_pUnknown00;
    MovieSoundPlayer* m_pMovie;    // +0x04
    void SetSound(bool bEnabled) { if (m_pMovie) m_pMovie->SetSoundEnabled(bEnabled); }
};

bool __cdecl UI_PlayCredits() {   // 0x005fd740
    g_pWorldController->m_pMenuController->PlayMenuClick();
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    GetPrivateProfileStringA("Movies", "Credits", "mw_credits.bik", pcBuffer, 0x200, ".\\Morrowind.ini");
    g_pGame->m_pLoadScreenManager->ClearMovieState(true);
    ((LoadScreenMovie*)g_pGame->m_pLoadScreenManager)->SetSound(false);
    g_pGame->m_pLoadScreenManager->Open(pcBuffer, true, false, false, false, false, false);
    while (g_pGame->m_pLoadScreenManager->IsMoviePlaying()) g_pGame->m_pLoadScreenManager->Render(true, true, true);
    // Without a game running the main menu's picture comes back.
    if (g_pWorldController->m_pGvarCharGenState->m_fValue == 0.0f) {
        g_bCreditsReturnToMainMenu = true;
        ((LoadScreenMovie*)g_pGame->m_pLoadScreenManager)->SetSound(true);
        g_pGame->m_pLoadScreenManager->StopMovie(true);
        sprintf(pcBuffer, "%s\\menu_morrowind.tga", "Textures");
        g_pGame->m_pLoadScreenManager->ShowSplash(pcBuffer, true, true);
    }
    return true;
}
