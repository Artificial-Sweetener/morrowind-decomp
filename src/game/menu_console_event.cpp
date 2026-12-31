// An event handler that says whether the source of the event is the console.
#include <game/ui.h>

extern UI_ID g_idMenuConsole;    // 0x007d2ecc

bool __cdecl UI_IsConsoleEvent(Element* pElement, int iEvent, int iA, int iB, Element* pSource) {   // 0x0058f790
    if (!pSource) return false;
    if (pSource->m_id == g_idMenuConsole) return true;
    return false;
}
