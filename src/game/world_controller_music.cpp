// WorldController::UpdateEventMusic.
#include <game/audio_controller.h>
#include <game/global_variable.h>
#include <game/mob_manager.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

// m_iMusicSituation, and SelectNextMusicTrack's argument for the first two.
enum MusicSituation {
    MUSIC_EXPLORE = 0,
    MUSIC_BATTLE = 1,
    MUSIC_SPECIAL = 2               // the title music, or a track a script asked for
};

static inline bool IsNearZero(float f) { return f > 0.0f ? f < 0.001f : -f < 0.001f; }

void WorldController::UpdateEventMusic() {   // 0x0040f7c0
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    if (!m_pAudioController || !m_pAudioController->IsDirectSoundAvailable()) return;
    m_pAudioController->CommitDeferredSettings();
    m_pAudioController->UpdateMusic();
    // Storing through the alias rounds the volume to single precision before it is
    // tested; otherwise VC6 tests the value that is still on the FPU stack.
    float fVolume;
    volatile float& fStoredVolume = fVolume;
    fStoredVolume = m_pAudioController->GetMusicVolume();
    bool bPlaying = (m_pAudioController->m_uiMusicFlags >> 1) & 1;
    if (IsNearZero(fVolume)) return;
    if (m_iMusicSituation == MUSIC_SPECIAL && bPlaying) return;
    if (m_pGvarCharGenState->m_fValue == 0.0f && !bPlaying) {
        if (m_pAudioController) {
            m_pAudioController->ChangeMusicTrack("Data Files/Music/Special/morrowind title.mp3", 1000, m_pAudioController->GetMusicVolume());
            m_iMusicSituation = MUSIC_SPECIAL;
        }
        return;
    }
    if (m_pMobManager->m_pProcessManager->IsFighting()) {
        if (m_iMusicSituation != MUSIC_EXPLORE && bPlaying) return;
        if (SelectNextMusicTrack(MUSIC_BATTLE)) m_pAudioController->ChangeMusicTrack(pcPath, 1000, fVolume);
        m_iMusicSituation = MUSIC_BATTLE;
    } else {
        if (m_iMusicSituation == MUSIC_EXPLORE && bPlaying) return;
        if (SelectNextMusicTrack(MUSIC_EXPLORE)) m_pAudioController->ChangeMusicTrack(pcPath, 1000, fVolume);
        m_iMusicSituation = MUSIC_EXPLORE;
    }
}
