// The magic menu's enchanted item rows: which one is equipped, and which one
// is the current magic. Working names except where noted.
#include <game/actor.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_item_names;          // 0x007d43dc
extern UI_ID g_idMenuMagic_item_costs;          // 0x007d4300
extern UI_ID g_idMenuMagic_item_percents;       // 0x007d4394
extern UI_ID g_idMenuMagic_Item;                // 0x007d4360: the row's object
extern UI_ID g_idMenuMagic_ItemData;            // 0x007d4420: the row's item data

void __cdecl UI_SetPartSelectState1(Element*, bool);   // 0x0064caa0
void __cdecl UI_SetPartSelectState2(Element*, bool);   // 0x0064cae0
void __cdecl UI_SetPartSelectState4(Element*, bool);   // 0x0064cb20

static inline bool IsInList(IteratedList* pList, BaseObject* pObject, ItemData* pItemData) {
    for (IteratedList::Node* pNode = pList->GetFirst(); pNode; pNode = pList->GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
        if (pStack->m_pObject == pObject && pStack->m_pItemData == pItemData) return true;
    }
    return false;
}

// Each row's three columns: the current magic is shown active, an equipped
// item normal, and any other item disabled. MWSE name.
void UI_MagicMenu_UpdateEnchantedItemSelection() {   // 0x005e2e80
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;
    pMenu->TimingUpdate();
    Element* pNames = pMenu->Get58(g_idMenuMagic_item_names);
    Element* pCosts = pMenu->Get58(g_idMenuMagic_item_costs);
    Element* pPercents = pMenu->Get58(g_idMenuMagic_item_percents);
    Element** ppName = pNames->m_vChildren.begin();
    Element** ppCost = pCosts->m_vChildren.begin();
    Element** ppPercent = pPercents->m_vChildren.begin();
    for (; ppName != pNames->m_vChildren.end(); ++ppName, ++ppCost, ++ppPercent) {
        Element* pName = *ppName;
        Element* pCost = *ppCost;
        Element* pPercent = *ppPercent;
        PropertyKey kItem = *(PropertyKey*)&g_idMenuMagic_Item;
        BaseObject* pObject = (BaseObject*)pName->GetProperty(kItem, 8, 0, 0).m_pPointer;
        PropertyKey kItemData = *(PropertyKey*)&g_idMenuMagic_ItemData;
        ItemData* pItemData = (ItemData*)pName->GetProperty(kItemData, 8, 0, 0).m_pPointer;
        IteratedList* pEquipment = &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kEquipment;
        bool bEquipped = IsInList(pEquipment, pObject, pItemData);
        bool bCurrent = false;
        EquipmentStack* pCurrent = &g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem;
        if (pCurrent && pCurrent->m_pObject == pObject && pCurrent->m_pItemData == pItemData) bCurrent = true;
        if (!pObject) continue;
        if (!bEquipped && !bCurrent) {
            UI_SetPartSelectState2(pName, true);
            UI_SetPartSelectState2(pCost, true);
            UI_SetPartSelectState2(pPercent, true);
        } else if (bCurrent) {
            UI_SetPartSelectState4(pName, true);
            UI_SetPartSelectState4(pCost, true);
            UI_SetPartSelectState4(pPercent, true);
        } else {
            UI_SetPartSelectState1(pName, true);
            UI_SetPartSelectState1(pCost, true);
            UI_SetPartSelectState1(pPercent, true);
        }
    }
}
