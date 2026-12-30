// Cancel the unfinished enchantment and restore the inventory tiles.
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern bool g_bEnchantingService;
extern Enchantment* g_pUnknown7D363C;
extern UI_ID g_idMenuEnchantment_Item;
extern UI_ID g_idMenuEnchantment_SoulGem;

void UI_InventoryAddTile(int, InventoryTile*);
bool UI_DialogKeyHandler(Element*, int, int, int, Element*);

static inline void* GetPointer(Element* pSlot, PropertyKey kKey) {
    PropertyValue kValue;
    kValue = pSlot->GetProperty(*(int*)&kKey, 8, 0, 0);
    return kValue.m_pPointer;
}

// Each slot uses the soul gem key for the object and the item key for its stack data.
static inline void RestoreTile(Element* pSlot) {
    PropertyKey kGem;
    kGem.m_id = g_idMenuEnchantment_SoulGem;
    BaseObject* pItem = (BaseObject*)GetPointer(pSlot, kGem);
    ItemData* pData = (ItemData*)GetPointer(pSlot, *(PropertyKey*)&g_idMenuEnchantment_Item);
    InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(pItem, pData, 2);
    if (pTile) UI_InventoryAddTile(1, pTile);
}

bool UI_CancelEnchantment(Element* pElement, int, int, int, Element*) {
    if (!pElement) return true;
    delete g_pUnknown7D363C;
    g_pUnknown7D363C = 0;

    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (!pMenu) return true;
    Element* pSlot = pMenu->Get58(g_idMenuEnchantment_Item);
    if (!pSlot) return true;
    RestoreTile(pSlot);
    pSlot = pMenu->Get58(g_idMenuEnchantment_SoulGem);
    if (!pSlot) return true;
    RestoreTile(pSlot);

    g_pWorldController->m_pInventoryData->ClearIcons(2);
    g_pWorldController->m_pInventoryData->AddInventoryItems(
        &g_pWorldController->GetMobilePlayer()->GetNPCInstance()->m_kInventory, 2);
    UI_UpdateInventoryTiles();
    UI_UpdateInventoryWindowTitle();

    Element* pOpen = UI_FindMenu(g_idMenuEnchantment);
    if (pOpen) delete pOpen;
    g_pWorldController->m_pMenuController->m_pMenuInputController->m_pTextInputFocus = 0;
    Element* pDialog = UI_FindMenu(g_idMenuDialog);
    if (pDialog && g_bEnchantingService) UI_DialogKeyHandler(pDialog, 0, 0, 0, pDialog);
    else UI_RequestMenuModeOff(0);
    return true;
}
