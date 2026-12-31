// The buttons of the audio menu that close it (MenuAudio): each finds the menu,
// does what Game does before a menu goes away, deletes the menu and opens the
// next one.
#include <game/ui.h>
#include <game/game.h>
#include <game/world_controller.h>
#include <game/audio_controller.h>

extern UI_ID g_idMenuAudio;     // 0x007d265c
extern UI_ID g_idMenuAudio_MasterSlider;    // 0x007d259c
extern UI_ID g_idMenuAudio_VoiceSlider;     // 0x007d2640
extern UI_ID g_idMenuAudio_MusicSlider;     // 0x007d2624
extern UI_ID g_idMenuAudio_DetailSlider;    // 0x007d2674
extern UI_ID g_idMenuAudio_3DButton;        // 0x007d2572
extern UI_ID g_idPartScrollBar_current;     // 0x007d8078

void AdjustLoopingSoundsVolume();

void UI_CloseAudioMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (g_pGame) g_pGame->SaveOptions();
    if (pMenu) delete pMenu;
}

bool UI_AudioToVideo() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (g_pGame) g_pGame->SaveOptions();
    if (pMenu) delete pMenu;
    UI_OpenVideoMenu();
    return true;
}

bool UI_AudioToControls() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (g_pGame) g_pGame->SaveOptions();
    if (pMenu) delete pMenu;
    UI_OpenControlsMenu();
    return true;
}

bool UI_AudioToPrefs() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (g_pGame) g_pGame->SaveOptions();
    if (pMenu) delete pMenu;
    UI_OpenPrefsMenu();
    return true;
}

bool UI_AudioToGame() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (g_pGame) g_pGame->SaveOptions();
    if (pMenu) delete pMenu;
    UI_OpenGameMenu(0);
    return true;
}

bool UI_AudioMasterSlider() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pSlider = pMenu->FindChild(g_idMenuAudio_MasterSlider);
        PropertyKey kKey;
        kKey.m_id = g_idPartScrollBar_current;
        int iValue = pSlider->GetProperty(kKey, 1, 0, 0).m_iInteger;
        g_pWorldController->m_pAudioController->m_ucVolumeMaster = iValue;
        pMenu->PerformLayout(1);
        AdjustLoopingSoundsVolume();
    }
    return true;
}

bool UI_AudioVoiceSlider() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pSlider = pMenu->FindChild(g_idMenuAudio_VoiceSlider);
        PropertyKey kKey;
        kKey.m_id = g_idPartScrollBar_current;
        int iValue = pSlider->GetProperty(kKey, 1, 0, 0).m_iInteger;
        g_pWorldController->m_pAudioController->m_ucVolumeVoice = (unsigned char)((float)(iValue * 0.01f) * 250.0f);
        pMenu->PerformLayout(1);
    }
    return true;
}

bool UI_AudioDetailSlider() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pSlider = pMenu->FindChild(g_idMenuAudio_DetailSlider);
        PropertyKey kKey;
        kKey.m_id = g_idPartScrollBar_current;
        int iValue = pSlider->GetProperty(kKey, 1, 0, 0).m_iInteger;
        g_pWorldController->m_pAudioController->m_ucVolumeFootsteps = (unsigned char)((float)(iValue * 0.01f) * 250.0f);
        pMenu->PerformLayout(1);
    }
    return true;
}

// Passing the property value by value keeps the integer conversion separate
// from the scaling and preserves the audio controller load order in VC6.
static inline void SetMusicVolumeFromSlider(PropertyValue kSliderValue) {
    float fPercent = (float)(kSliderValue.m_iInteger);
    g_pWorldController->m_pAudioController->SetMusicVolume(fPercent * 0.01f);
}

bool UI_AudioMusicSlider() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pSlider = pMenu->FindChild(g_idMenuAudio_MusicSlider);
        PropertyKey kKey;
        kKey.m_id = g_idPartScrollBar_current;
        SetMusicVolumeFromSlider(pSlider->GetProperty(kKey, 1, 0, 0));
        pMenu->PerformLayout(1);
    }
    return true;
}

bool UI_Audio3DButton() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (pMenu) {
        pMenu->TimingUpdate();
        Element* pButton = pMenu->FindChild(g_idMenuAudio_3DButton);
        if (g_pWorldController->m_pAudioController->GetUnknown18()) {
            g_pWorldController->m_pAudioController->SetUnknown18(0);
            pButton->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_s3dSoftware));
        } else {
            g_pWorldController->m_pAudioController->SetUnknown18(2);
            pButton->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_s3dHardware));
        }
        pMenu->PerformLayout(1);
    }
    return true;
}

void UI_OpenAudioMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuAudio);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuAudio);
        UI_BuildAudioMenu(pMenu);
    }
    UI_SetOptionsPage(3);
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
    pMenu->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)&ReturnTrueHandler, 0x20);
}
