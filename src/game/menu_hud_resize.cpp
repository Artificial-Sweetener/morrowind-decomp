// The HUD window's resize handler. Function names are working names.
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_main;                    // 0x007d4b02

void UI_LayoutMultiMenu(int iUnknown);                    // 0x005f43a0
bool __cdecl UI_MainMenuPaneEvent(Element* pElement, int iEvent, int iA, int iB, Element* pSource);   // 0x005f58b0

bool __cdecl UI_HudResized(Element* pSource) {   // 0x005f5c90
    Element* pMenu = pSource->GetTopLevelParent();
    Element* pHud = UI_FindMenu(g_idMenuMulti);
    if (!pHud) {
        UI_LayoutMultiMenu(1);
        pHud = UI_FindMenu(g_idMenuMulti);
    }
    bool bPending = pMenu->m_iUpdateReqTimestamp != 0;
    pHud->Get58(g_idMenuMulti_main);
    pMenu->TimingUpdate();
    if (g_pWorldController->m_pMenuController->m_pMenuInputController->m_iModifierKeys & MODIFIER_SHIFT) {
        if ((short)pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_HOME, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
            PropertyValue kFalse;
            kFalse.m_iInteger = UI_PROPERTY_FALSE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_HOME, kFalse, 0x10);
            UIEventCallback pfnShow = (UIEventCallback)pMenu->GetProperty((int)UI_PROPERTY_MOVE_ABROAD, 0x20, 0, 0).m_pPointer;
            if (pfnShow) pfnShow(pMenu, UI_PROPERTY_MOVE_ABROAD, 0, 0, pMenu);
        } else {
            PropertyValue kTrue;
            kTrue.m_iInteger = UI_PROPERTY_TRUE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_HOME, kTrue, 0x10);
            UIEventCallback pfnHide = (UIEventCallback)pMenu->GetProperty((int)UI_PROPERTY_MOVE_HOME, 0x20, 0, 0).m_pPointer;
            if (pfnHide) pfnHide(pMenu, UI_PROPERTY_MOVE_HOME, 0, 0, pMenu);
        }
        UI_SaveMenuPosition(pMenu, 0);
        pMenu->SetVisible(true);
    } else {
        UI_MainMenuPaneEvent(pMenu, UI_PROPERTY_DOUBLE_CLICK, 0, 0, pMenu);
    }
    if (!bPending && pMenu->m_iUpdateReqTimestamp) {
        pMenu->PerformLayout(1);
        UI_ScrollPane_UpdateScrollBars(pMenu);
    }
    return true;
}
