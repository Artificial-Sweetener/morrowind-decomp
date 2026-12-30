// Update the charge shown on one enchanted item in the magic menu.
#include <math.h>
#include <stdio.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/string_buffer.h>
#include <game/ui.h>

extern UI_ID g_idMenuMagic_item_names;
extern UI_ID g_idMenuMagic_item_costs;
extern UI_ID g_idMenuMagic_item_percents;
extern UI_ID g_idMenuMagic_Item;
extern UI_ID g_idMenuMagic_ItemData;

static inline void ClearItemData(Element* pRow) {
    PropertyValue kEmpty;
    kEmpty.m_iInteger = 0;
    pRow->SetProperty((Property)g_idMenuMagic_ItemData, kEmpty, 1);
}

void UI_UpdateItemCharge(ItemData* pItemData, bool bFull) {   // 0x005e1db0
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;
    pMenu->TimingUpdate();

    char* pcText = g_kThreadSafeStringBuffer.Get();
    Element* pNames = pMenu->Get58(g_idMenuMagic_item_names);
    Element* pCosts = pMenu->Get58(g_idMenuMagic_item_costs);
    Element* pCharges = pMenu->Get58(g_idMenuMagic_item_percents);

    std::vector<Element*>::iterator itName = pNames->m_vChildren.begin();
    std::vector<Element*>::iterator itCost = pCosts->m_vChildren.begin();
    std::vector<Element*>::iterator itCharge = pCharges->m_vChildren.begin();
    for (; itName != pNames->m_vChildren.end(); ++itName, ++itCost, ++itCharge) {
        Element* pCost = *itCost;
        Element* pName = *itName;
        Element* pCharge = *itCharge;
        PropertyKey kData = *(PropertyKey*)&g_idMenuMagic_ItemData;
        if (pName->GetProperty(kData, 8, 0, 0).m_pPointer != pItemData) continue;

        if (bFull) {
            ClearItemData(pName);
            ClearItemData(pCost);
            ClearItemData(pCharge);

            PropertyKey kItem = *(PropertyKey*)&g_idMenuMagic_Item;
            Object* pItem = (Object*)pName->GetProperty(kItem, 8, 0, 0).m_pPointer;
            sprintf(pcText, "/%i", pItem->GetEnchantment()->m_usMaxCharge);
            pCharge->SetText(pcText);
        } else {
            sprintf(pcText, "/%i", (int)ceil(pItemData->m_fCharge));
            pCharge->SetText(pcText);
        }
        return;
    }
}
