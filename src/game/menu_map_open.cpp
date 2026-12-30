// Creating or refreshing the map menu. Function names are working names unless
// MWSE's.
#include <game/menu_frame_calls.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMap_panel;                     // 0x007d45ae
extern UI_ID g_idMenuMap_pane;                      // 0x007d4750
extern UI_ID g_idMenuMap_world_map_created;         // 0x007d4664
extern UI_ID g_idPartDragMenu_on_resizing;          // 0x007d7992


void __cdecl UI_BuildMapMenu(Element* pMenu);          // 0x005e8de0
void __cdecl LoadMenuPosition(Element* pMenu, int iArg);   // 0x005972c0
void __cdecl UI_MapHoverWorld(Element* pElement, int iProperty, int iData0, int iData1, Element* pSource);   // 0x005ed310
void __cdecl UI_MapHoverLocal(Element*, int, int, int, Element*);   // 0x005ed850
bool __cdecl UI_MapUpdateCells(Element*);   // 0x005ec250
void UI_UpdateMapNotes();                           // 0x005e99c0
void UI_OnMapDestroy();                             // 0x005e9830
void UI_MapMouseOver();                             // 0x005eb650
void UI_HudResized();                               // 0x005f5c90
void UI_MapResized();                               // 0x005eddb0: working name
void UI_MapKey();                                   // 0x00727b50: working name

static inline void SetUpNewMap(Element* pMenu) {
    if (!UI_RestoreSavedLayout(pMenu, g_idMenuMap, g_idMenuMap_panel, (short)g_idMenuMap_pane, UI_PROPERTY_NULL)) {
        UI_BuildMapMenu(pMenu);
    }
    pMenu->SetProperty(UI_PROPERTY_DESTROY, (int)UI_OnMapDestroy, 8);
    pMenu->SetProperty(UI_PROPERTY_UPDATE, (int)UI_MapMenuToggleEvent, 0x20);
    pMenu->SetProperty(UI_PROPERTY_PRE_UPDATE, (int)UI_MapMouseOver, 0x20);
    pMenu->SetProperty(UI_PROPERTY_DOUBLE_CLICK, (int)UI_HudResized, 0x20);
    pMenu->SetEventHandler(UI_PROPERTY_BECOME_FRONT, (void*)UI_MapKey);
    pMenu->SetEventHandler(UI_PROPERTY_LEAVE_MENU_MODE, (void*)UI_MapResized);
    pMenu->SetEventHandler((unsigned short)g_idPartDragMenu_on_resizing, (void*)UI_MapMenuUpdateEvent);
}

void UI_OpenMapMenu() {   // 0x005e95a0
    Element* pMenu = UI_FindMenu(g_idMenuMap);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuMap);
        SetUpNewMap(pMenu);
    }
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    PropertyValue kOn;
    kOn.m_iInteger = UI_PROPERTY_FALSE;
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMap_world_map_created, kOn, 0x10);
    LoadMenuPosition(pMenu, 0);
    bool bVisible = pMenu->m_bVisibleAtLastUpdate;
    pMenu->SetVisible(true);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    UI_MapHoverWorld(pMenu, UI_PROPERTY_NULL, 0, 0, pMenu);
    UI_UpdateMapMarkers(0, 0);
    UI_MapUpdateCells(pMenu);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    UI_MapHoverLocal(pMenu, UI_PROPERTY_NULL, 0, 0, pMenu);
    UI_UpdateMapMarkers(0, 0);
    UI_MapUpdateCells(pMenu);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    pMenu->SetVisible(bVisible);
    UI_UpdateMapNotes();
    FrameCall kCall;
    kCall.m_pElement = pMenu;
    kCall.m_pfnHandler = UI_MapFrameUpdate;
    g_pWorldController->m_pMenuController->m_pMenuInputController->AddFrameCall(kCall);
    pMenu->PerformLayout(1);
}
