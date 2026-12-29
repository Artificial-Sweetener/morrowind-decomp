// TES3::NonDynamicData: finding model files that were exported with their
// textures inside.
#include <windows.h>
#include <stdio.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/string_buffer.h>

// The buffer is never freed.
void NonDynamicData::CheckEmbeddedTextures(const char* pcPath) {
    HANDLE hFile = CreateFileA(pcPath, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
        FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_READONLY, 0);
    if (hFile == INVALID_HANDLE_VALUE) return;
    unsigned int uiSize = GetFileSize(hFile, 0);
    if (uiSize) {
        char* pcData = new char[uiSize];
        unsigned long uiRead;
        ReadFile(hFile, pcData, uiSize, &uiRead, 0);
        if (uiRead == uiSize && uiSize > 15) {
            for (unsigned int i = 0; i < uiSize - 15; i++) {
                if (pcData[i] == 'N' && pcData[i + 1] == 'i' && pcData[i + 2] == 'R' && pcData[i + 3] == 'a'
                    && pcData[i + 4] == 'w' && pcData[i + 5] == 'I' && pcData[i + 6] == 'm' && pcData[i + 7] == 'a'
                    && pcData[i + 8] == 'g' && pcData[i + 9] == 'e' && pcData[i + 10] == 'D' && pcData[i + 11] == 'a'
                    && pcData[i + 12] == 't' && pcData[i + 13] == 'a') {
                    char* pcMessage = g_kThreadSafeStringBuffer.Get();
                    sprintf(pcMessage, "Export \"%s\" again without textures embedded.\r\n", pcPath);
                    ReportWarning(pcMessage);
                    break;
                }
            }
        }
    }
    CloseHandle(hFile);
}
