// Find the magic menu row for the current power, spell or enchanted item.
#include <game/item_data.h>
#include <game/magic_menu.h>
#include <game/mobile.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_power_names;          // 0x007d4318: power names
extern UI_ID g_idMenuMagic_spell_names;
extern UI_ID g_idMenuMagic_item_names;
extern UI_ID g_idMenuMagic_Spell;
extern UI_ID g_idMenuMagic_Item;
extern UI_ID g_idMenuMagic_ItemData;

typedef std::vector<Element*>::iterator RowIterator;

Element* UI_FindReadiedMagicEntry(bool bFirst) {   // 0x005e16a0
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    Spell* pSpell = 0;
    MagicSourceCombo* pCurrent = &g_pWorldController->GetMobilePlayer()->m_kCurrentSpell;
    EquipmentStack* pStack = &g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem;
    if (!pCurrent || !pCurrent->m_pSpell) return 0;
    if (!pStack || !pStack->m_pObject) pSpell = pCurrent->m_pSpell;
    if (!pMenu) return 0;

    RowIterator it;
    if (pSpell) {
        Element* pNames = pMenu->Get58(g_idMenuMagic_power_names);
        for (it = pNames->m_vChildren.begin(); it != pNames->m_vChildren.end(); ++it) {
            Element* pRow = *it;
            PropertyKey kKey = *(PropertyKey*)&g_idMenuMagic_Spell;
            if (pSpell == pRow->GetProperty(kKey, 8, 0, 0).m_pPointer)
                return pRow;
        }
        pNames = pMenu->Get58(g_idMenuMagic_spell_names);
        for (it = pNames->m_vChildren.begin(); it != pNames->m_vChildren.end(); ++it) {
            Element* pRow = *it;
            PropertyKey kKey = *(PropertyKey*)&g_idMenuMagic_Spell;
            if (pSpell == pRow->GetProperty(kKey, 8, 0, 0).m_pPointer)
                return pRow;
        }
        return 0;
    }

    Element* pNames = pMenu->Get58(g_idMenuMagic_item_names);
    for (it = pNames->m_vChildren.begin(); it != pNames->m_vChildren.end(); ++it) {
        Element* pRow = *it;
        PropertyKey kObject = *(PropertyKey*)&g_idMenuMagic_Item;
        BaseObject* pObject = (BaseObject*)pRow->GetProperty(kObject, 8, 0, 0).m_pPointer;
        PropertyKey kData = *(PropertyKey*)&g_idMenuMagic_ItemData;
        ItemData* pData = (ItemData*)pRow->GetProperty(kData, 8, 0, 0).m_pPointer;
        if (pStack->m_pObject != pObject || pData != pStack->m_pItemData) continue;
        if (IsItemDataStackable(pData, pObject, false)) {
            ++it;
            if (it == pNames->m_vChildren.end()) return pRow;

            // A stack can have trailing rows for the same object with no instance data.
            Element* pNext = *it;
            Element* pLast = pNext;
            PropertyKey kNextObject = *(PropertyKey*)&g_idMenuMagic_Item;
            BaseObject* pNextObject = (BaseObject*)pNext->GetProperty(kNextObject, 8, 0, 0).m_pPointer;
            PropertyKey kNextData = *(PropertyKey*)&g_idMenuMagic_ItemData;
            ItemData* pNextData = (ItemData*)pNext->GetProperty(kNextData, 8, 0, 0).m_pPointer;
            if (pNextObject != pObject || pNextData) return pRow;
            if (bFirst) return pRow;

            // Save the matching row before advancing to test its successor.
            while (pNextObject == pObject && !pNextData && it != pNames->m_vChildren.end()) {
                ++it;
                pLast = pNext;
                if (it == pNames->m_vChildren.end()) break;
                pNext = *it;
                PropertyKey kLastObject = *(PropertyKey*)&g_idMenuMagic_Item;
                pNextObject = (BaseObject*)pNext->GetProperty(kLastObject, 8, 0, 0).m_pPointer;
                PropertyKey kLastData = *(PropertyKey*)&g_idMenuMagic_ItemData;
                pNextData = (ItemData*)pNext->GetProperty(kLastData, 8, 0, 0).m_pPointer;
            }
            return pLast;
        }
        return pRow;
    }
    return 0;
}
