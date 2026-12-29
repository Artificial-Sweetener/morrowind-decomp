// Finding and opening the files of the game's data.
#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <game/archive.h>
#include <game/archive_file.h>
#include <game/asset_files.h>

#define INI_FILE ".\\Morrowind.ini"

FileStream* CreateDefaultFileStream(const char* pcPath, int iMode, unsigned int uiBufferSize);   // 0x00693f80
// A message box, unless a handler is set. Working name.
void ShowFileMessage(const char* pcText, const char* pcCaption);   // 0x00694460
FileStream* OpenAssetFile(const char* pcPath, int iMode, unsigned int uiBufferSize);

static inline void SetFileStreamFactory(FileStream* (*pfnCreate)(const char*, int, unsigned int)) {
    g_pfnCreateFileStream = pfnCreate;
    if (!pfnCreate) g_pfnCreateFileStream = CreateDefaultFileStream;
}

void OpenArchives() {   // 0x0047a600
    SetFileStreamFactory(OpenAssetFile);
    g_pArchives = new ArchiveList;
    if (GetPrivateProfileIntA("General", "TryArchiveFirst", 0, INI_FILE) != (unsigned int)-1) {
        g_pArchives->Add("Data Files\\Morrowind.bsa");
        char acText[MAX_PATH];
        char acArchive[MAX_PATH];
        int i = 0;
        sprintf(acText, "Archive %d", i);
        while (GetPrivateProfileStringA("Archives", acText, "", acArchive, sizeof(acArchive), INI_FILE)) {
            sprintf(acText, "%s%s", "Data Files\\", acArchive);
            g_pArchives->Add(acText);
            i++;
            sprintf(acText, "Archive %d", i);
        }
    }
    FILE* pList = fopen("ArchiveInvalidationList.txt", "r");
    if (pList) {
        char acLine[MAX_PATH];
        char* pcName;
        do {
            pcName = fgets(acLine, sizeof(acLine), pList);
            if (pcName) {
                pcName[strlen(pcName) - 1] = 0;
                if (!g_pArchives->DropFile(pcName)) {
                    ShowFileMessage(pcName, "Invalidater file not in archive, remove from list or fix name.");
                }
            }
        } while (pcName);
        fclose(pList);
    }
}

void CloseArchives() {   // 0x0047a7e0
    if (g_pArchives) {
        delete g_pArchives;
    }
    g_pfnCreateFileStream = CreateDefaultFileStream;
}

FileStream* OpenAssetFile(const char* pcPath, int iMode, unsigned int uiBufferSize) {   // 0x0047a810
    FileStream* pFile = 0;
    char acFound[MAX_PATH * 3];
    if (iMode == DiskFile::MODE_WRITE) {
        pFile = new DiskFile(pcPath, iMode, uiBufferSize);
    } else {
        int iPlace = ResolveAssetPath(pcPath, acFound);
        if (iPlace != ASSET_NOT_FOUND) {
            if (iPlace == ASSET_IN_ARCHIVE) {
                pFile = g_pArchives->OpenFile(acFound, 0);
            } else {
                pFile = new DiskFile(acFound, iMode, uiBufferSize);
            }
        }
    }
    return pFile;
}

int ResolveAssetPath(const char* pcPath, char* pcFound) {   // 0x0047a960
    char acExtension[3];
    acExtension[0] = 0;
    bool bInGameFolder = false;
    bool bAbsolute;
    if (pcPath[1] == ':') {
        bAbsolute = true;
    } else {
        bAbsolute = false;
        if (pcPath[0] == '.' && pcPath[1] == '\\') {
            bInGameFolder = true;
            pcPath += 2;
        }
    }
    char acName[MAX_PATH];
    strcpy(acName, pcPath);
    char* pcExtension = acName + strlen(acName) - 3;
    if (pcExtension[-1] == '.' && (!_stricmp(pcExtension, "tga") || !_stricmp(pcExtension, "bmp"))) {
        acExtension[0] = pcExtension[0];
        acExtension[1] = pcExtension[1];
        acExtension[2] = pcExtension[2];
        pcExtension[0] = 'd';
        pcExtension[1] = 'd';
        pcExtension[2] = 's';
    } else {
        pcExtension = 0;
    }
    int iPlace = ASSET_NOT_FOUND;
    do {
        if (bAbsolute) {
            if (_access(acName, 0) != -1) iPlace = ASSET_IN_FOLDER;
        } else if (g_pArchives && g_pArchives->HasFile(acName, 0)) {
            iPlace = ASSET_IN_ARCHIVE;
        } else {
            if (!bInGameFolder) {
                char acDataPath[MAX_PATH];
                strcpy(acDataPath, "Data Files\\");
                strcat(acDataPath, acName);
                if (_access(acDataPath, 0) != -1) {
                    strcpy(acName, acDataPath);
                    iPlace = ASSET_IN_FOLDER;
                }
            }
            if (iPlace == ASSET_NOT_FOUND && _access(acName, 0) != -1) iPlace = ASSET_IN_FOLDER;
        }
        if (iPlace == ASSET_NOT_FOUND) {
            if (!pcExtension) {
                if (pcFound) *pcFound = 0;
                return ASSET_NOT_FOUND;
            }
            // The file as it was asked for.
            pcExtension[0] = acExtension[0];
            pcExtension[1] = acExtension[1];
            pcExtension[2] = acExtension[2];
            pcExtension = 0;
        }
    } while (iPlace == ASSET_NOT_FOUND);
    if (pcFound) strcpy(pcFound, acName);
    return iPlace;
}
