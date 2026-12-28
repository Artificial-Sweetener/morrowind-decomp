// WorldController: starting the game.
#include <windows.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/input_controller.h>
#include <game/language.h>
#include <game/mouse_controller.h>
#include <game/region.h>
#include <game/splash_controller.h>
#include <game/ui.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

void WorldController::InitializeAudio() {   // 0x0040e6d0
    delete m_pAudioController;
    m_pAudioController = new AudioController((HWND)m_hWndParent);
    if (m_pAudioController->IsDirectSoundAvailable()) {
        m_pAudioController->SetListenerDistanceFactor(0.024f);
        m_pAudioController->SetListenerDopplerFactor(1.0f);
        m_pAudioController->SetListenerRolloffFactor(1.0f);
        m_pAudioController->SetListenerDistanceFactor(0.05f);
    }
}

void WorldController::Initialize(int iUnused, int iViewWidth) {   // 0x0040e4b0
    LoadLanguageFromINI();
    m_pInputController = new InputController((HINSTANCE)m_hInstance, InputController::USE_GAMEPADS | InputController::USE_MOUSE | InputController::USE_KEYBOARD);
    m_pMenuController = new MenuController;
    LoadFonts();
    SetViewWidth(iViewWidth);
    m_pMouseController->LoadCursors();
    m_pMouseController->SetCursor(-1, 0);
    InitializeAudio();
    WIN32_FIND_DATA kFile;
    m_iCountMusicTracksBattle = 0;
    m_iCountMusicTracksExplore = 0;
    HANDLE hFind = FindFirstFile("Data Files/Music/Battle/*.mp3", &kFile);
    if (hFind != INVALID_HANDLE_VALUE) {
        m_iCountMusicTracksBattle++;
        while (FindNextFile(hFind, &kFile)) m_iCountMusicTracksBattle++;
        FindClose(hFind);
    }
    hFind = FindFirstFile("Data Files/Music/Explore/*.mp3", &kFile);
    if (hFind != INVALID_HANDLE_VALUE) {
        m_iCountMusicTracksExplore++;
        while (FindNextFile(hFind, &kFile)) m_iCountMusicTracksExplore++;
        FindClose(hFind);
    }
}

void WorldController::InitDataHandler(NiNode* pA, NiNode* pB, NiNode* pC, NiNode* pD, NiNode* pE) {   // 0x0040e790
    g_pDataHandler = new DataHandler("Data Files\\", pA, pB, pC, pD, pE);
    WeatherController* pWeather = m_pWeatherController;
    pWeather->m_pDataHandler = g_pDataHandler;
    g_pDataHandler->SetShowActorDrawBounds(GetPrivateProfileInt("General", "DrawBound", 0, ".\\Morrowind.ini") != 0);
    m_pSplashController = new SplashController;
    IteratedList* pRegions = g_pDataHandler->m_pNonDynamicData->m_pRegions;
    for (IteratedList::Node* p = pRegions->GetFirst(); p; p = pRegions->GetNext()) ((Region*)p->m_pData)->RandomizeWeather();
}
