// Clicking a tile of the inventory menu, or dropping the item on the cursor
// there. Function names are working names.
#include <game/inventory_data.h>
#include <game/object.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuInventory_Thing;               // 0x007d3a70
extern UI_ID g_idMenuInventory_Container;           // 0x007d398a
extern UI_ID g_idMenuInventory_scrollpane;          // 0x007d3b44
extern UI_ID g_idPartHelpMenu_originallocation;     // 0x007d7bc8

Element* UI_GetScrollPaneFrame(Element* pScrollPane);             // 0x00649cc0
Element* WidgetScrollPane_GetContentPane(Element* pScrollPane);   // 0x00649ca0
void UI_SelectInventoryTile(InventoryTile* pTile, int iCount, Element* pElement);   // 0x005cbae0
void UI_InventoryAddTile(int iUnknown, InventoryTile* pTile);     // 0x005cbcc0 (MWSE)
void UI_ShowCountMenu(const char* pcName, float fCount, InventoryTile* pTile, Element* pElement, int iA, int iB);   // 0x00603170
bool UI_BarterClickTile(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005a4180

// The input state read for the shift and control keys. Working names.
struct UI_KeyState {
    char m_acHeader[0x9C];
    unsigned int m_uiModifiers;                     // +0x9C
};

// Without an item on the cursor, picks up the clicked tile: all of it with
// shift, one with control, and otherwise it asks for a count. With one, puts it
// into the inventory. Then the menu is updated.
bool UI_InventoryOnUpdateDrag(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005cb530
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (pMenu) {
        Element* pCursor = UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON);
        if (!pCursor) {
            Element* pScrollPane = pMenu->FindChild(g_idMenuInventory_scrollpane);
            Element* pFrame = UI_GetScrollPaneFrame(pScrollPane);
            Element* pContent = WidgetScrollPane_GetContentPane(pScrollPane);
            if (pSource == pFrame || pSource == pContent) return true;
            PropertyKey kThing = *(PropertyKey*)&g_idMenuInventory_Thing;
            InventoryTile* pTile = (InventoryTile*)pSource->GetProperty(kThing, 8, 0, 0).m_pPointer;
            if (pTile) {
                pSource = pTile->m_pElement;
                bool bBarter = false;
                if (UI_FindMenu(g_idMenuBarter)) bBarter = true;
                PropertyKey kContainer;
                kContainer.m_id = g_idMenuInventory_Container;
                int iContainer = pMenu->GetProperty(kContainer, 8, 0, 0).m_iInteger;
                pSource->SetProperty((Property)(unsigned short)g_idMenuInventory_Container, iContainer, 8);
                g_pWorldController->PlayItemUpDownSound(pTile->m_pItem, 0, 0);
                unsigned int uiKeys =
                    ((UI_KeyState*)g_pWorldController->m_pMenuController->m_pMenuInputController)->m_uiModifiers;
                if (uiKeys & 4) {
                    UI_SelectInventoryTile(pTile, pTile->m_iCount, pSource);
                    if (bBarter) UI_BarterClickTile(pMenu, 0, 0, 0, pMenu);
                } else if (pTile->m_iCount != 1 && !(uiKeys & 2)) {
                    if (bBarter) {
                        int iCount = pTile->m_iCount;
                        UI_ShowCountMenu(pTile->m_pItem->GetName(), (float)iCount, pTile, pSource, 1, 0);
                    } else {
                        UI_SelectInventoryTile(pTile, 0, pSource);
                    }
                } else {
                    UI_SelectInventoryTile(pTile, 1, pSource);
                    if (bBarter) UI_BarterClickTile(pMenu, 0, 0, 0, pMenu);
                }
            } else {
                return false;
            }
        } else {
            PropertyKey kLocation;
            kLocation.m_id = g_idPartHelpMenu_originallocation;
            InventoryTile* pTile = (InventoryTile*)pCursor->GetProperty(kLocation, 8, 0, 0).m_pPointer;
            g_pWorldController->PlayItemUpDownSound(pTile->m_pItem, 1, 0);
            UI_InventoryAddTile(1, pTile);
        }
    }
    MenuInventory_OnUpdate(pMenu, UI_EVENT_UPDATE, iData0, iData1, pSource);
    return true;
}
