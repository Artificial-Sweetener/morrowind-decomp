// The log of the steps of saving and loading, ProgramFlow.txt.
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <game/program_flow.h>

void LogProgramFlow(const char* pcFormat, ...) {
    va_list pArguments;
    va_start(pArguments, pcFormat);
    char acLine[1300];
    int iTime = GetTickCount();
    int iSeconds = iTime / 1000;
    int iLength = sprintf(acLine, "%02d%02d%02d: ", iSeconds / 60 % 60, iSeconds % 60, iTime / 500 % 100);
    vsprintf(acLine + iLength, pcFormat, pArguments);
    strcat(acLine, "\r\n");
    HANDLE hFile = CreateFileA("ProgramFlow.txt", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (hFile != INVALID_HANDLE_VALUE) {
        DWORD dwWritten;
        SetFilePointer(hFile, 0, 0, FILE_END);
        WriteFile(hFile, acLine, strlen(acLine), &dwWritten, 0);
        FlushFileBuffers(hFile);
        CloseHandle(hFile);
    }
    va_end(pArguments);
}
