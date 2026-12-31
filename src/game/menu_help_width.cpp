// Sizing the help menu to a given width, or to the map menu's frame while in
// menu mode. Function names are working names.
#include <stdlib.h>
#include <game/ui.h>
#include <game/ui_element_dimensions.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_help_box;                // 0x007d4a60
extern UI_ID g_idPartHelpMenu_main;                 // 0x007d7b60

static inline int GetLeftPadding(const Element* pElement) {
    return pElement->m_iPaddingLeft <= 0 ? pElement->m_iPaddingAllSides : pElement->m_iPaddingLeft;
}

static inline int GetRightPadding(const Element* pElement) {
    if (pElement->m_iPaddingRight <= 0) return pElement->m_iPaddingAllSides;
    return pElement->m_iPaddingRight;
}

static inline int UI_InnerWidth(Element* pElement, int iWidth) {
    int iLeft = GetLeftPadding(pElement);
    int iRight = GetRightPadding(pElement);
    return iWidth - iRight - iLeft;
}
static inline void UI_SetMaximumWidth(Element* p, int iWidth) {
    if (p->m_iMaxWidth != iWidth) {
        p->m_bFlagSizeChanged = true;
    }
    p->m_iMaxWidth = iWidth;
}

static inline void UI_SetPropertyOf(Element* p, int iProperty, int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    p->SetProperty((Property)iProperty, kValue, 0x10);
}

void __cdecl UI_SizeHelpMenu(int iWidth) {   // 0x0063fcb0
    Element* pHelp = UI_FindHelpLayerMenu((UI_ID)UI_ID_HELP_MENU);
    if (!pHelp) {
        return;
    }
    Element* pMain = pHelp->FindChild(g_idPartHelpMenu_main);
    UI_SetMaximumWidth(pHelp, iWidth);
    UI_SetMaximumWidth(pMain, UI_InnerWidth(pMain, iWidth));
    if (g_pWorldController->m_bFlagMenuMode) {
        Element* pHud = UI_FindMenu(g_idMenuMulti);
        if (pHud) {
            Element* pFrame = pHud->FindChild(g_idMenuMulti_help_box);
            if (pFrame) {
                UI_SetPropertyOf(pHelp, UI_PROPERTY_XBOX_BUTTON_Y, UI_PROPERTY_TRUE);
                UI_SetMaximumWidth(pHelp, UI_GetWidth(pFrame));
                pHelp->SetWidth(UI_GetWidth(pFrame));
                pHelp->SetAutoWidth(false);
                UI_SetMaximumWidth(pMain, UI_InnerWidth(pHelp, UI_GetWidth(pFrame)));
                pMain->SetWidth(UI_InnerWidth(pHelp, UI_GetWidth(pFrame)));
                pMain->SetAutoWidth(false);
                UI_SetPropertyOf(pMain, UI_PROPERTY_WRAP_TEXT, UI_PROPERTY_TRUE);
            }
        }
    }
}
