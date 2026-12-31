// WorldController::SelectNextMusicTrack.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <game/util.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

static inline bool SelectTrack(char* pcPath, const char* pcPattern, int iCount) {
    int iTrack = TES3_Rand(0) % iCount + 1;
    WIN32_FIND_DATAA kData;
    HANDLE hFind = FindFirstFileA(pcPattern, &kData);
    if (hFind != INVALID_HANDLE_VALUE) {
        while (--iTrack) {
            if (!FindNextFileA(hFind, &kData)) goto fail;
        }
        FindClose(hFind);
        strcat(pcPath, kData.cFileName);
        return true;
    fail:
        FindClose(hFind);
    }
    return false;
}

static inline void FormatMusicPath(char* pcPath, char* pcPattern, const char* pcDirectory) {
    sprintf(pcPath, pcDirectory);
    sprintf(pcPattern, "%s*.mp3", pcPath);
}

bool WorldController::SelectNextMusicTrack(int iSituation) {
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char* pcPattern = g_kThreadSafeStringBuffer.GetSecondary();
    int iCount;
    switch (iSituation) {
    case 0:
        iCount = m_iCountMusicTracksExplore;
        FormatMusicPath(pcPath, pcPattern, "Data Files/Music/Explore/");
        break;
    case 1:
        // Preserve VC6's separate battle case before it merges the shared work.
        goto battle;
    default:
    battle:
        iCount = m_iCountMusicTracksBattle;
        FormatMusicPath(pcPath, pcPattern, "Data Files/Music/Battle/");
        break;
    }
    if (iCount) return SelectTrack(pcPath, pcPattern, iCount);
    return false;
}
