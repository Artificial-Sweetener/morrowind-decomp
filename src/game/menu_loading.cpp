// The loading menu (MenuLoading).
#include <game/ui.h>
#include <game/world_controller.h>


void UI_DestroyLoadingMenu() {
    g_bLoadingMenuShown = false;
    g_pWorldController->m_pMenuController->LeaveLoadingMenuMode();
    Element* pMenu = UI_FindMenu(g_idMenuLoading);
    if (pMenu) delete pMenu;
}
