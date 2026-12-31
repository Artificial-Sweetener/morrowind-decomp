// Finds a scroll bar's parts by their names and keeps a pointer to each.
#include <string.h>
#include <string>
#include <game/ui.h>

extern UI_ID g_idPartScrollBar_left_arrow;     // 0x007d80a0
extern UI_ID g_idPartScrollBar_right_arrow;    // 0x007d8066
extern UI_ID g_idPartScrollBar_bar_back;       // 0x007d8062
extern UI_ID g_idPartScrollBar_elevator;       // 0x007d7fce

void UI_CreateScrollBarParts(Element* pBar);   // 0x00645eb0: working name

static inline const char* GetElementName(Element* pElement) {
    return ((std::string*)pElement->m_aName)->c_str();
}

void UI_AttachScrollBarParts(Element* pBar) {   // 0x00645d00: working name
    int iFound = 0;
    for (std::vector<Element*>::iterator it = pBar->m_vChildren.begin(); it != pBar->m_vChildren.end(); ++it) {
        Element* pChild = *it;
        if (!strcmp(GetElementName(pChild), "scroll_left_arrow")) {
            pBar->SetProperty((Property)g_idPartScrollBar_left_arrow, (int)pChild, 8);
            iFound |= 1;
        } else if (!strcmp(GetElementName(pChild), "scroll_right_arrow")) {
            pBar->SetProperty((Property)g_idPartScrollBar_right_arrow, (int)pChild, 8);
            iFound |= 2;
        } else if (!strcmp(GetElementName(pChild), "scroll_bar_back")) {
            pBar->SetProperty((Property)g_idPartScrollBar_bar_back, (int)pChild, 8);
            iFound |= 4;
        } else if (!strcmp(GetElementName(pChild), "scroll_elevator")) {
            pBar->SetProperty((Property)g_idPartScrollBar_elevator, (int)pChild, 8);
            iFound |= 8;
        }
    }
    if (iFound != 0xF) UI_CreateScrollBarParts(pBar);
}
