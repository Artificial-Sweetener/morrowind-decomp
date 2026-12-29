// Character generation: checks that the picked skills/attributes in the pick list are
// valid before moving on; otherwise shows the matching message.
#include <game/class.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern Class* g_pCustomClass;                   // 0x007d32d0: the one the player is making

int __cdecl UI_CountSkillSlots(int);   // 0x005ba7b0

bool UI_CheckChargenPicks() {
    if (g_pCustomClass->m_aiAttributes[0] == g_pCustomClass->m_aiAttributes[1]) {
        UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage25), 0, true);
        return false;
    }
    for (int i = 0; i < 5; ++i) {
        if (UI_CountSkillSlots(g_pCustomClass->m_aiSkills[i * 2 + 1]) > 1 || UI_CountSkillSlots(g_pCustomClass->m_aiSkills[i * 2]) > 1) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage24), 0, true);
            return false;
        }
    }
    return true;
}
