// A menu event: pass the element's two stored pointers on, then close the menu.
#include <game/ui.h>

extern UI_ID g_idMenuMagic_object;                 // 0x007d4524
extern UI_ID g_idMenuMagic_extra;                 // 0x007d4518
extern UI_ID g_idMenuMagicSelect;                 // 0x007d4570

void SetQuickMenuSlot(int iKind, void* pA, void* pB, int iFlag);   // 0x006084e0

bool UI_PickEventClose(Element* pSource, int iB, int iC, int iD, Element* pElement) {
    if (pSource) {
        PropertyKey kA = *(PropertyKey*)&g_idMenuMagic_object;
        void* pA = pElement->GetProperty(kA, 8, 0, 0).m_pPointer;
        PropertyKey kB = *(PropertyKey*)&g_idMenuMagic_extra;
        void* pB = pElement->GetProperty(kB, 8, 0, 0).m_pPointer;
        SetQuickMenuSlot(2, pA, pB, 0);
        Element* pMenu = UI_FindMenu(g_idMenuMagicSelect);
        if (pMenu) {
            PropertyValue kNone;
            kNone.m_iInteger = UI_PROPERTY_NULL;
            pMenu->SetProperty(UI_PROPERTY_DESTROY, kNone, 0x10);
            delete pMenu;
        }
    }
    return true;
}
