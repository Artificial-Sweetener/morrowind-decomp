// TES3::NonDynamicData: saving the game, and opening a save game to load it.
#include <windows.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/save_file_name.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>
#include <game/world_controller.h>

// These are declared here and not in the shared headers: more names there
// change the code of other functions.
enum SaveGameSetting {
    GMST_sInvalidSaveGameMsg = 0x25B,
    GMST_sMissingMastersMsg = 0x25E,
    GMST_sChangedMastersMsg = 0x25F
};

struct SaveFile : public TES3File {
    void SetFlag20(bool bSet);   // 0x004b6210: m_uiFlags bit 5
    void SetFlag08(bool bSet);   // 0x004b62c0: m_uiFlags bit 3
};

int ResolveAssetPath(const char* pcPath, char* pcOut);   // 0x0047a960

// ReportWarning with a question: the result is the button pressed (IDYES or
// IDNO). Working name.
int AskWarning(const char* pcFormat, ...);   // 0x00477b50

bool NonDynamicData::SaveGame(const char* pcFileName, const char* pcName) {
    DebugTrace("Begin SaveGame...");
    char acFileName[_MAX_PATH];
    char acPath[_MAX_PATH];
    acFileName[0] = 0;
    acPath[0] = 0;
    m_bIsSavingOrLoading = true;
    CreateDirectoryA("Saves", 0);
    if (pcFileName && strlen(pcFileName)) {
        strcpy(acFileName, pcFileName);
        char* pcExtension = strrchr(acFileName, '.');
        if (!pcExtension || _stricmp(pcExtension, ".ess")) strcat(acFileName, ".ess");
    } else {
        CreateSaveFileName(pcName, acFileName);
    }
    if (GetCurrentDirectoryA(sizeof(acPath), acPath) && strlen(acPath)) strcat(acPath, "\\Saves\\");
    TES3File* pFile = new TES3File(acPath, acFileName, 0);
    bool bSaved = false;
    if (pFile) {
        if (pcName && strlen(pcName)) {
            strcpy(pFile->m_szDescription, pcName);
        } else {
            strcpy(pFile->m_szDescription, g_szEmptyString);
        }
        ((SaveFile*)pFile)->SetFlag20(true);
        pFile->SetToLoad(true);
        ((SaveFile*)pFile)->SetFlag08(true);
        m_pSaveGameDuringLoadSave = pFile;
        g_pDataHandler->WaitForBackgroundThread();
        bSaved = WriteRecords(0, 0) != 0;
        DetachSaveGame();
        m_pSaveGameDuringLoadSave = 0;
        if (bSaved) {
            delete m_pLastLoadedOrSavedGame;
            m_pLastLoadedOrSavedGame = pFile;
        } else {
            delete pFile;
        }
    }
    m_bIsSavingOrLoading = false;
    g_pDataHandler->AllowBackgroundThread();
    DebugTrace("End SaveGame...");
    return bSaved;
}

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
    ((SaveFile*)pFile)->SetFlag20(true);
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
