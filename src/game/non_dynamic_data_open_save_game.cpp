// TES3::NonDynamicData: opening a save game to load it.
#include <windows.h>
#include <string.h>
#include <game/active_file.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/save_file_name.h>
#include <game/string_buffer.h>
#include <game/util.h>
#include <game/world_controller.h>

// These are declared here and not in the shared headers: more names there
// change the code of other functions.
enum SaveGameSetting {
    GMST_sInvalidSaveGameMsg = 0x25B,
    GMST_sMissingMastersMsg = 0x25E,
    GMST_sChangedMastersMsg = 0x25F
};

int ResolveAssetPath(const char* pcPath, char* pcOut);   // 0x0047a960

// ReportWarning with a question: the result is the button pressed (IDYES or
// IDNO). Working name.
int AskWarning(const char* pcFormat, ...);   // 0x00477b50

TES3File* NonDynamicData::OpenSaveGame(const char* pcFileName) {
    char acFileName[_MAX_PATH];
    char acPath[_MAX_PATH];
    acFileName[0] = 0;
    acPath[0] = 0;
    char* pcFullPath = g_kThreadSafeStringBuffer.Get();
    if (pcFileName && strlen(pcFileName)) {
        strcpy(acFileName, pcFileName);
        char* pcExtension = strrchr(acFileName, '.');
        if (!pcExtension || _stricmp(pcExtension, ".ess")) strcat(acFileName, ".ess");
    } else {
        strcpy(acFileName, "quiksave.ess");
    }
    if (GetCurrentDirectoryA(sizeof(acPath), acPath) && strlen(acPath)) strcat(acPath, "\\Saves\\");
    strcpy(pcFullPath, acPath);
    strcat(pcFullPath, acFileName);
    if (!ResolveAssetPath(pcFullPath, 0)) return 0;
    TES3File* pFile = new TES3File(acPath, acFileName, 0);
    if (!pFile) return 0;
    ((ActiveFile*)pFile)->SetFlag20(true);
    if (pFile->ReadHeader()) {
        ReportWarning((const char*)g_pWorldController->GetGameSettingValue(GMST_sInvalidSaveGameMsg));
        delete pFile;
        return 0;
    }
    m_bAllSavegameMastersMatchLoadOrder = true;
    if (!pFile->CheckActiveMasters(m_pGameFiles)) {
        if (AskWarning((const char*)g_pWorldController->GetGameSettingValue(GMST_sMissingMastersMsg)) == IDNO) {
            delete pFile;
            return 0;
        }
        m_bAllSavegameMastersMatchLoadOrder = false;
    } else if (pFile->HasAlteredMasters()) {
        if (AskWarning((const char*)g_pWorldController->GetGameSettingValue(GMST_sChangedMastersMsg)) == IDNO) {
            delete pFile;
            return 0;
        }
        m_bAllSavegameMastersMatchLoadOrder = false;
    }
    return pFile;
}
