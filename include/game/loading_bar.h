// Moving the loading screen's bar. The original inlines this in the functions
// that load the game's files.
#ifndef GAME_LOADING_BAR_H
#define GAME_LOADING_BAR_H

#include <game/game.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

static inline float GetDeltaTime() {
    return g_pWorldController->m_fDeltaTime;
}

// False when the bar did not move. A new splash screen comes every five seconds.
static inline bool MoveLoadingBar(float fPercent) {
    if (UI_SetLoadingProgress(fPercent)) {
        if (g_pGame->m_pLoadScreenManager && g_pGame->m_pLoadScreenManager->m_iState == LOAD_SCREEN_SPLASH) {
            g_pWorldController->UpdateDeltaTime();
            g_fSplashTimer += GetDeltaTime();
            if (g_fSplashTimer > 5.0f) {
                char* pcPath = g_kThreadSafeStringBuffer.Get();
                g_pGame->m_pLoadScreenManager->PickSplash(pcPath, SPLASH_KIND_FLAG_ANY);
                g_pGame->GetLoadScreenManager()->SetSplashImage(pcPath);
                g_fSplashTimer = 0.0f;
            }
        }
        g_pGame->RenderNextFrame(0);
        return true;
    }
    return false;
}

#endif // GAME_LOADING_BAR_H
