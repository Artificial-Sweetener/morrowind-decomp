// Saving what an actor is wearing.
#include <game/actor.h>
#include <game/debug.h>
#include <game/tes3_file.h>

// The position of an item's data in its stack: -1 without any, -2 if the stack
// has none.
static inline int FindData(ItemStack* pStack, ItemData* pItemData) {
    int iResult = -1;
    if (pItemData) {
        if (pStack->m_pVariables) {
            for (int i = 0; i < (int)pStack->m_pVariables->m_uiSize; i++) {
                if (pStack->m_pVariables->m_pData[i] == pItemData) {
                    iResult = i;
                    break;
                }
            }
        } else {
            iResult = -2;
        }
    }
    return iResult;
}

// In the file an equipment entry holds the position of its stack in the
// inventory and that of the item data in the stack, not pointers.
void Actor::SaveWornList(TES3File* pFile) {   // 0x00494fa0
    if (!&m_kInventory || !&m_kInventory.m_kItemStacks || !&m_kEquipment) {
        ReportWarning("SaveWornList early exit for '%s'.", PhysicalObject::GetObjectID());
        return;
    }
    for (IteratedList::Node* pNode = m_kEquipment.GetFirst(); pNode; pNode = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
        if (pStack && pStack->m_pObject) {
            int iIndex = 0;
            for (IteratedList::Node* pItemNode = m_kInventory.m_kItemStacks.GetFirst(); pItemNode;
                iIndex++, pItemNode = m_kInventory.m_kItemStacks.GetNext()) {
                ItemStack* pItem = (ItemStack*)pItemNode->m_pData;
                if (pItem && pItem->m_pObject == pStack->m_pObject) {
                    EquipmentStack kSaved;
                    kSaved.m_pObject = (BaseObject*)iIndex;
                    kSaved.m_pItemData = (ItemData*)FindData(pItem, pStack->m_pItemData);
                    pFile->WriteChunkData('XDIW', &kSaved, sizeof(kSaved));
                    goto Next;
                }
            }
            ReportWarning("SaveWornList could not find worn item '%s' on '%s'.", pStack->m_pObject->GetObjectID(), PhysicalObject::GetObjectID());
        }
Next:;
    }
}
