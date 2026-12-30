// Inventory stack and item data operations.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/item_data.h>
#include <game/string_buffer.h>

void Inventory::DeleteItemData(BaseObject* pObject, ItemData* pItemData) {
    bool bDone = false;
    for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode; pNode = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pObject && pStack->m_pVariables) {
            for (unsigned int i = 0; pStack->m_pVariables && i < pStack->m_pVariables->m_uiSize && !bDone; i++) {
                if (pStack->m_pVariables->m_pData[i] == pItemData) {
                    pStack->m_pVariables->RemoveAndFill(i);
                    delete pItemData;
                    bDone = true;
                    if (pStack->m_pVariables->m_uiSize < 1) {
                        delete pStack->m_pVariables;
                        pStack->m_pVariables = 0;
                    }
                }
            }
        }
        if (bDone) break;
    }
}

// Copy a stack into an inventory. Live stacks share object pointers. Before
// resolution the object and owner fields hold separately owned names.
static inline void CopyStackVariables(ItemData* pCopy, ItemData* pSource) {
    Script* pScript = (Script*)pSource->m_pScript;
    if (pScript) {
        pCopy->m_pVariables = new ScriptVariables;
        // This copy reserves four bytes per variable in all three arrays.
        if (pScript->m_kHeader.m_uiFloatCount && pSource->m_pVariables->m_pfFloatValues) {
            pCopy->m_pVariables->m_pfFloatValues = (float*)malloc(pScript->m_kHeader.m_uiFloatCount * 4);
            memcpy(pCopy->m_pVariables->m_pfFloatValues, pSource->m_pVariables->m_pfFloatValues,
                pScript->m_kHeader.m_uiFloatCount * 4);
        }
        if (pScript->m_kHeader.m_uiLongCount && pSource->m_pVariables->m_plLongValues) {
            pCopy->m_pVariables->m_plLongValues = (long*)malloc(pScript->m_kHeader.m_uiLongCount * 4);
            memcpy(pCopy->m_pVariables->m_plLongValues, pSource->m_pVariables->m_plLongValues,
                pScript->m_kHeader.m_uiLongCount * 4);
        }
        if (pScript->m_kHeader.m_uiShortCount && pSource->m_pVariables->m_psShortValues) {
            pCopy->m_pVariables->m_psShortValues = (short*)malloc(pScript->m_kHeader.m_uiShortCount * 4);
            memcpy(pCopy->m_pVariables->m_psShortValues, pSource->m_pVariables->m_psShortValues,
                pScript->m_kHeader.m_uiShortCount * 4);
        }
    }
}

void Inventory::AddStack(ItemStack* pStack) {
    if (!pStack) return;
    ItemStack* pCopy = new ItemStack;
    m_kItemStacks.AddTail(pCopy);
    pCopy->m_iCount = pStack->m_iCount;
    pCopy->m_pVariables = 0;
    if (m_ucFlags & 1) {
        pCopy->m_pObject = pStack->m_pObject;
        if (!pStack->m_pVariables) return;
        pCopy->m_pVariables = new ItemDataArray;
        unsigned int uiCount = pStack->m_pVariables->m_uiSize;
        if (!uiCount) return;
        pCopy->m_pVariables->SetSize(uiCount);
        for (unsigned int i = 0; i < uiCount; ++i) {
            ItemData* pSource = pStack->m_pVariables->m_pData[i];
            if (pSource) {
                ItemData* pData = new ItemData;
                pCopy->m_pVariables->SetAt(i, pData);
                pData->m_iCount = pSource->m_iCount;
                pData->m_pRequirement = pSource->m_pRequirement;
                pData->m_iCondition = pSource->m_iCondition;
                pData->m_iSoul = pSource->m_iSoul;
                pData->m_pOwner = pSource->m_pOwner;
                pData->m_pScript = pSource->m_pScript;
                if (pSource->m_pVariables) CopyStackVariables(pData, pSource);
            }
        }
    } else {
        char* pcName = g_kThreadSafeStringBuffer.Get();
        if (pStack->m_pObject) {
            strcpy(pcName, (const char*)pStack->m_pObject);
            pCopy->m_pObject = (BaseObject*)malloc(strlen(pcName) + 1);
            strcpy((char*)pCopy->m_pObject, pcName);
        }
        if (!pStack->m_pVariables) return;
        pCopy->m_pVariables = new ItemDataArray;
        unsigned int uiCount = pStack->m_pVariables->m_uiSize;
        if (!uiCount) return;
        pCopy->m_pVariables->SetSize(uiCount);
        for (unsigned int i = 0; i < uiCount; ++i) {
            ItemData* pSource = pStack->m_pVariables->m_pData[i];
            if (pSource) {
                ItemData* pData = new ItemData;
                pCopy->m_pVariables->SetAt(i, pData);
                pData->m_iCount = pSource->m_iCount;
                pData->m_pRequirement = pSource->m_pRequirement;
                pData->m_iCondition = pSource->m_iCondition;
                pData->m_iSoul = pSource->m_iSoul;
                pData->m_pScript = pSource->m_pScript;
                if (pSource->m_pOwner) {
                    strcpy(pcName, (const char*)pSource->m_pOwner);
                    pData->m_pOwner = malloc(strlen(pcName) + 1);
                    strcpy((char*)pData->m_pOwner, pcName);
                }
                if (pSource->m_pVariables) CopyStackVariables(pData, pSource);
            } else {
                ItemDataArray* pArray = pCopy->m_pVariables;
                if (i < pArray->m_uiMaxSize) pArray->RemoveAt(i);
            }
        }
    }
}
