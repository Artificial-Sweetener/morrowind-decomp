// The file name a UI element shows, its own or one it takes from above.
#include <game/ui.h>
#include <game/util.h>

const char* Element::GetFilename() {   // 0x00580fc0
    if (GetProperty(UI_PROPERTY_FILENAME_INHERIT, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
        for (Element* p = this; p && p != g_pUIMainRoot && p != g_pUIHelpRoot; p = p->m_pParent) {
            if (p->m_strFilename != g_szEmptyString) return p->m_strFilename.c_str();
        }
        return g_pUIMainRoot->m_strFilename.c_str();
    }
    return m_strFilename.c_str();
}
