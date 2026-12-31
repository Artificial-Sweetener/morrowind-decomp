// Marks three elements (found by id) with the same property value.
#include <game/ui.h>

extern UI_ID g_idMenuNotify1;                 // 0x007d4d2c
extern UI_ID g_idMenuNotify2;                 // 0x007d4cc8
extern UI_ID g_idMenuNotify3;                 // 0x007d4d10
extern UI_ID g_idMenuNotify_timestamp;                 // 0x007d4ca4

void __cdecl UI_StackNotifications();   // 0x005f97d0

void UI_MarkThreeElements() {
    Element* pA = UI_FindHelpLayerMenu(g_idMenuNotify1);
    Element* pB = UI_FindHelpLayerMenu(g_idMenuNotify2);
    Element* pC = UI_FindHelpLayerMenu(g_idMenuNotify3);
    if (pC) {
        PropertyValue kFalse;
        kFalse.m_iInteger = UI_PROPERTY_FALSE;
        pC->SetProperty(g_idMenuNotify_timestamp, kFalse, 0x10);
    }
    if (pB) {
        PropertyValue kFalse;
        kFalse.m_iInteger = UI_PROPERTY_FALSE;
        pB->SetProperty(g_idMenuNotify_timestamp, kFalse, 0x10);
    }
    if (pA) {
        PropertyValue kFalse;
        kFalse.m_iInteger = UI_PROPERTY_FALSE;
        pA->SetProperty(g_idMenuNotify_timestamp, kFalse, 0x10);
    }
    UI_StackNotifications();
}
