// Sort all tiles, then refresh the menu for the requested tile type.
#include <algorithm>
#include <game/inventory_data.h>
#include <game/ui.h>

bool UI_ContentsOnUpdate(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005b4790: working name
bool UI_BarterOnUpdate(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);     // 0x005a3e80

struct InventoryTileLess {
    bool operator()(InventoryTile* pLeft, InventoryTile* pRight) const { return CompareInventoryTiles(pLeft, pRight); }
};

// 0x00631ea0
void InventoryData::SortTiles(int iTileType) {
    std::sort(m_vecTiles.begin(), m_vecTiles.end(), InventoryTileLess());
    if (iTileType == TILE_TYPE_INVENTORY) {
        MenuInventory_OnUpdate(UI_FindMenu(g_idMenuInventory), UI_PROPERTY_UPDATE, 0, 0, UI_FindMenu(g_idMenuInventory));
    } else if (iTileType == 4) {
        UI_ContentsOnUpdate(UI_FindMenu(g_idMenuContents), UI_PROPERTY_UPDATE, 0, 0, UI_FindMenu(g_idMenuContents));
    } else if (iTileType == TILE_TYPE_BARTER) {
        UI_BarterOnUpdate(UI_FindMenu(g_idMenuBarter), UI_PROPERTY_UPDATE, 0, 0, UI_FindMenu(g_idMenuBarter));
    }
}
