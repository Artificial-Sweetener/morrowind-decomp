// Naming a new save file.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <game/save_file_name.h>
#include <game/string_buffer.h>

#define SAVE_NAME_LETTERS 8

void CreateSaveFileName(const char* pcName, char* pcFileName) {
    if (pcFileName) {
        char* pcPrefix = g_kThreadSafeStringBuffer.Get();
        char* pcPath = g_kThreadSafeStringBuffer.GetSecondary();
        int iLength = 0;
        if (pcName) {
            for (int i = 0; pcName[i] && iLength < SAVE_NAME_LETTERS; i++) {
                if (isalnum(pcName[i])) pcPrefix[iLength++] = pcName[i];
            }
            pcPrefix[iLength] = 0;
        }
        if (!iLength) strcpy(pcPrefix, "SaveGame");
        bool bFree = false;
        short sNumber = 0;
        do {
            sprintf(pcFileName, "%s%04X.ess", pcPrefix, sNumber);
            sprintf(pcPath, ".\\Saves\\%s", pcFileName);
            WIN32_FIND_DATAA kFound;
            HANDLE hFind = FindFirstFileA(pcPath, &kFound);
            if (hFind == INVALID_HANDLE_VALUE) {
                bFree = true;
            } else {
                FindClose(hFind);
            }
            sNumber++;
        } while (!bFree);
    }
}
