// TES3::Inventory: initialize the script state of each item in a scripted stack.
#include <stdlib.h>
#include <game/actor.h>
#include <game/item_data.h>

void Inventory::CreateScriptedItemData() {
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        Script* pScript = pStack->m_pObject->GetScript();
        int iCount = abs(pStack->m_iCount);
        if (!pScript || iCount <= 0) continue;

        if (!pStack->m_pVariables) pStack->m_pVariables = new ItemDataArray;
        for (unsigned int i = 0; i < (unsigned int)iCount; i++) {
            ItemData* pItemData = 0;
            if (i < pStack->m_pVariables->m_uiSize) {
                pItemData = pStack->m_pVariables->m_pData[i];
            }
            if (!pItemData) {
                pItemData = CreateItemData(pStack->m_pObject);
                pStack->m_pVariables->AddFirstEmpty(pItemData);
            }
            if (!pItemData->m_pScript) {
                pItemData->m_pScript = pScript;
                if (pItemData->m_pScript) {
                    pItemData->m_pVariables = ((Script*)pItemData->m_pScript)->CopyVariables();
                }
            }
        }
    }
}
