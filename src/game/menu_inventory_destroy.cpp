// Tears down the inventory menu: logs the trace, clears the selection list, removes its
// handler property and deletes it.
#include <game/ui.h>
#include <game/debug.h>
#include <game/iterated_list.h>


void UI_DestroyInventoryMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (pMenu) {
        DebugTrace(pMenu, UI_GetIDName(g_idMenuInventory));
        g_kPlayerWeapons.RemoveAll();
        pMenu->RemoveProperty(UI_PROPERTY_DESTROY);
        delete pMenu;
    }
    g_kPlayerWeapons.RemoveAll();
}
