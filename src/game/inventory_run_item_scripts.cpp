// TES3::Inventory: run carried item scripts against a temporary reference.
#include <game/actor.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/item_data.h>
#include <game/object_type.h>
#include <game/reference.h>

void Inventory::RunItemScripts(Reference* pReference) {
    static Reference kItem;
    Cell* pCell = pReference->GetCell();
    if (!pCell) pCell = g_pDataHandler->GetCurrentCell();
    kItem.SetOwningCollection(&pCell->m_kPersistentRefs);
    kItem.m_kPosition = pReference->m_kPosition;
    kItem.SetActionReference(pReference);

    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (!pStack->m_pVariables) continue;
        unsigned int uiSize = pStack->m_pVariables->m_uiSize;
        for (unsigned int i = 0; i < uiSize; i++) {
            ItemData* pItemData = pStack->m_pVariables->m_pData[i];
            if (!pItemData || !pItemData->m_pScript) continue;
            Script* pScript = (Script*)pItemData->m_pScript;
            if (!pScript->GetSharedStrings()) continue;
            if (pScript->m_kObjectType.Get() == OBJECT_TYPE_SCRIPT) {
                // The script can run another inventory scan and move this list's cursor.
                IteratedList::Node* pCursor = m_kItemStacks.m_pCursor;
                kItem.ReplaceAttachedItemData(pItemData);
                kItem.m_pBaseObject = (PhysicalObject*)pStack->m_pObject;
                ((Script*)pItemData->m_pScript)->Execute(&kItem, pItemData->m_pVariables, 0, pReference);
                kItem.ClearAttachedItemData();
                m_kItemStacks.m_pCursor = pCursor;
            } else {
                // The warning scan reuses the item index.
                for (i = 0; i < 24; i++) {
                    if (g_aiObjectTypeTags[i] == pStack->m_pObject->m_kObjectType.Get()) {
                        ReportWarning("Invalid script found on %s ID: \"%s\".",
                                      g_apcObjectTypeNames[i], ((PhysicalObject*)pStack->m_pObject)->GetObjectID());
                    }
                }
            }
        }
    }
    kItem.SetOwningCollection(0);
    kItem.m_pBaseObject = 0;
}
