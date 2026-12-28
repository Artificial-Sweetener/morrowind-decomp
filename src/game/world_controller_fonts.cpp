// WorldController::LoadFonts.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <game/debug.h>
#include <game/font.h>
#include <game/string_buffer.h>
#include <game/util.h>
#include <game/world_controller.h>

void WorldController::LoadFonts() {   // 0x0040f190
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char* pcName = g_kThreadSafeStringBuffer.GetSecondary();
    for (int i = 0; i < 3; i++) {
        sprintf(pcName, "Font %d", i);
        GetPrivateProfileString("Fonts", pcName, g_szEmptyString, pcName, 0x200, ".\\Morrowind.ini");
        if (strlen(pcName) == 0) {
            GetCurrentDirectory(0x200, pcPath);
            ReportError("Font %d not found in %s.\nCurrent path: %s.", i, ".\\Morrowind.ini", pcPath);
        }
        sprintf(pcPath, "%s\\%s.fnt", "Data Files\\Fonts", pcName);
        m_apFonts[i] = new Font(pcPath, true);
    }
}
