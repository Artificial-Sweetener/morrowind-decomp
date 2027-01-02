// Menu handlers: the click sound, and ending invisibility.
#include <game/audio_controller.h>
#include <game/mobile.h>
#include <game/sound.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_PlayMenuClick() {
    g_pWorldController->m_pSoundMenuClick->Play(0, g_pWorldController->m_pAudioController->m_ucVolumeMaster, 1.0f, true);
}
