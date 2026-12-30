// TES3::Reference script data: make sure the variables attachment of a
// reference has instanced ItemData for its base object's script.
#include <game/actor.h>
#include <game/item_data.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/script.h>

// The original inlined Reference::GetAttachment at every call here; spell
// the search out so this unit reproduces that (the out-of-line copy lives
// in reference.cpp).
static inline Attachment* FindAttachment(Reference* pReference, int iType) {
    for (Attachment* p = pReference->m_pAttachments; p; p = p->m_pNext) {
        if (p->m_iType == iType) return p;
    }
    return 0;
}

// Ensure the variables attachment has instanced script data.
void Reference::EnsureScriptDataIsInstanced() {
    Attachment* pAttachment = FindAttachment(this, ATTACHMENT_VARIABLES);
    bool bDeleted = (m_uiObjectFlags >> 5) & 1;
    if (bDeleted) return;
    if (pAttachment && ((ItemData*)pAttachment->m_pData)->m_pScript) return;
    BaseObject* pBaseObject = m_pBaseObject;
    Script* pScript = pBaseObject->GetScript();
    if (!pScript) goto tail;
    if (!pAttachment) {
        if (m_pBaseObject) {
            Attachment* pOld = FindAttachment(this, ATTACHMENT_VARIABLES);
            if (pOld) {
                ItemData* pOldData = (ItemData*)pOld->m_pData;
                if (pOldData) delete pOldData;
                RemoveAttachment(pOld);
            }
            SetAttachedItemData(CreateItemData(m_pBaseObject));
        }
        pAttachment = FindAttachment(this, ATTACHMENT_VARIABLES);
    }
    ((ItemData*)pAttachment->m_pData)->m_pScript = pScript;
    if (((ItemData*)pAttachment->m_pData)->m_pScript) {
        ((ItemData*)pAttachment->m_pData)->m_pVariables =
            ((Script*)((ItemData*)pAttachment->m_pData)->m_pScript)->CopyVariables();
    }
tail:
    int iType = pBaseObject->m_kObjectType.Get();
    if (iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_CONTAINER || iType == OBJECT_TYPE_NPC) {
        ((Actor*)pBaseObject)->m_kInventory.CreateScriptedItemData();
    }
}
