// Passing the player's input to a UI element.
#include <game/ui_element_part.h>

extern UI_ID g_idMenuConsole;           // 0x007d2ecc
extern Element* g_pHelpShownFor;        // 0x007d7c74: working name; the element the help menu is about
void UI_RequestClearHelpMenu();         // 0x00595e20
void UI_ClearAndHideHelpMenu();         // 0x00595e30

// UIEventCallback with the id as what it is; DispatchInputEvent passes it on as such.
typedef bool (__cdecl *ElementEventHandler)(Element* pElement, UI_ID idEvent, int iData0, int iData1, Element* pSource);

static inline ElementEventHandler GetEventHandler(Element* pElement, UI_ID idEvent) {
    return (ElementEventHandler)pElement->GetProperty(idEvent, 0x20, 0, 0).m_pPointer;
}

// Pressing brings the menu to the front, pointing at something shows its help;
// then the element's own handler for the event is called.
bool Element::DispatchInputEvent(UI_ID id, int iData0, int iData1, Element* pSource) {   // 0x00583460
    if (pSource->GetProperty(UI_PROPERTY_DISABLED, 0x10, 0, 0).m_eProperty != UI_PROPERTY_TRUE
        && (id == UI_PROPERTY_PRESSED || id == UI_PROPERTY_CLICK)) {
        Element* pMenu = TopLevelParent(pSource);
        Element* pFront = g_pUIMainRoot->m_vChildren.back();
        if (pMenu && pMenu != pFront && pMenu->m_bVisible) {
            bool bAllowed = true;
            if (pMenu->m_id != g_idMenuConsole) {
                ElementEventHandler pfnUnfocus = GetEventHandler(pFront, UI_PROPERTY_UNFOCUS);
                if (pfnUnfocus) bAllowed &= pfnUnfocus(pFront, UI_PROPERTY_UNFOCUS, iData0, iData1, pMenu);
            }
            if (bAllowed) {
                UI_BringMenuToFront(pMenu);
                ElementEventHandler pfnFocus = GetEventHandler(pMenu, UI_PROPERTY_FOCUS);
                if (pfnFocus) pfnFocus(pMenu, UI_PROPERTY_FOCUS, iData0, iData1, pFront);
            }
        }
    }
    bool bHandled = false;
    if (id == UI_PROPERTY_OVER || id == UI_PROPERTY_IDLE) {
        Element* pHelped = pSource;
        ElementEventHandler pfnHelp = GetEventHandler(pHelped, UI_PROPERTY_HELP);
        while (!pfnHelp && pHelped != g_pUIMainRoot) {
            pHelped = pHelped->m_pParent;
            pfnHelp = GetEventHandler(pHelped, UI_PROPERTY_HELP);
        }
        Element* pHelpMenu = UI_FindHelpLayerMenu(UI_ID_HELP_MENU);
        if (!pHelpMenu || !pHelpMenu->m_bVisibleAtLastUpdate || g_pHelpShownFor != pHelped) {
            if (pfnHelp) {
                if (id == UI_PROPERTY_OVER) {
                    Element* pMenu = TopLevelParent(pHelped);
                    if (!pMenu) pMenu = pHelped;
                    pfnHelp(pMenu, UI_PROPERTY_HELP, iData0, iData1, pHelped);
                    pHelpMenu = UI_FindHelpLayerMenu(UI_ID_HELP_MENU);
                    if (pHelpMenu && pHelpMenu->m_bVisibleAtLastUpdate) g_pHelpShownFor = pHelped;
                } else {
                    UI_RequestClearHelpMenu();
                }
            } else {
                UI_ClearAndHideHelpMenu();
            }
        }
    }
    if (pSource->GetProperty(UI_PROPERTY_DISABLED, 0x10, 0, 0).m_eProperty != UI_PROPERTY_TRUE || id == UI_PROPERTY_HELP) {
        ElementEventHandler pfnEvent = (ElementEventHandler)pSource->GetProperty(id, (unsigned char)0x20, this, true).m_pPointer;
        if (pfnEvent) {
            Element* pPart = FindPartRootOrComponent(UI_PROPERTY_NULL);
            if (!pPart) pPart = this;
            if (pPart->m_bVisible || id == UI_PROPERTY_IDLE) bHandled = pfnEvent(pPart, id, iData0, iData1, this);
        }
    }
    return bHandled;
}
