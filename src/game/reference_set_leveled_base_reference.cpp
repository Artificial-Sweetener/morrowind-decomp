// The two-way link between a leveled creature list and its spawned reference.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mobile_active.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/vector3.h>

// This caller uses the out-of-line CellMovedReference destructor.
struct MovedReferenceData {
    ~MovedReferenceData();   // 0x004db4d0
};

static inline Attachment* FindAttachment(Reference* pReference, int iType) {
    for (Attachment* p = pReference->m_pAttachments; p; p = p->m_pNext) {
        if (p->m_iType == iType) return p;
    }
    return 0;
}

static inline MobileObject* GetMobile(Reference* pReference) {
    Attachment* p = FindAttachment(pReference, ATTACHMENT_ACTOR_DATA);
    if (!p) return 0;
    return (MobileObject*)p->m_pData;
}

static inline Cell* GetOwningCell(Reference* pReference) {
    if (pReference->m_pOwningCollection) {
        Cell* pCell = pReference->m_pOwningCollection->m_pCell;
        if (pCell) return pCell;
    }
    return 0;
}

static inline void UnlinkAttachment(Reference* pReference, Attachment* pAttachment) {
    int iType = pAttachment->m_iType;
    Attachment* pPrev = 0;
    for (Attachment* p = pReference->m_pAttachments; p; p = p->m_pNext) {
        if (p->m_iType == iType) {
            if (pPrev) {
                pPrev->m_pNext = pAttachment->m_pNext;
                goto unlinked;
            }
            break;
        }
        pPrev = p;
    }
    pReference->m_pAttachments = pAttachment->m_pNext;
unlinked:
    delete pAttachment;
}

void Reference::SetLeveledBaseReference(Reference* pReference, bool bRemoveSpawn) {
    if (!m_pBaseObject) return;
    Attachment* pBase = FindAttachment(this, ATTACHMENT_LEVELED_BASE);
    switch (m_pBaseObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_CREATURE:
    case OBJECT_TYPE_NPC:
        break;
    case OBJECT_TYPE_LEVELED_CREATURE:
        if (pBase && pBase->m_pData && bRemoveSpawn) {
            ((Reference*)pBase->m_pData)->SetLeveledBaseReference(0, true);
            if (!g_pDataHandler->m_pNonDynamicData->IsSavingOrLoading()) {
                Reference* pSpawn = (Reference*)pBase->m_pData;
                Vector3 kOffset;
                kOffset.x = m_kPosition.x - pSpawn->m_kPosition.x;
                kOffset.y = m_kPosition.y - pSpawn->m_kPosition.y;
                kOffset.z = m_kPosition.z - pSpawn->m_kPosition.z;
                MobileObject* pMobile = GetMobile(pSpawn);
                // Keep active actors and distant actors that still have a mobile object.
                if ((!pMobile || !IsActive(pMobile)) && ((float)kOffset.GetLength() <= 8192.0f || !pMobile)) {
                    if (pSpawn->GetMovedReference()) {
                        Cell* pCell = GetOwningCell(this);
                        CellMovedReference* pMoved = pCell->FindMovedReference(pSpawn);
                        pCell->RemoveMovedReference(pMoved);
                        delete (MovedReferenceData*)pMoved;
                        ((Reference*)pBase->m_pData)->SetFlagMovedRef(false);
                    }
                    Reference* pOld = (Reference*)pBase->m_pData;
                    PhysicalObject* pObject = pOld->m_pBaseObject;
                    if (pOld) delete pOld;
                    if (pObject && pObject->IsActorInstance()) {
                        pObject->m_pReferenceToThis = 0;
                        g_pDataHandler->m_pNonDynamicData->DeleteObject(pObject);
                        delete pObject;
                    }
                }
            } else {
                ((Reference*)pBase->m_pData)->ResetVisualNode(0);
                ((Reference*)pBase->m_pData)->SetDeleted(true);
            }
            pBase->m_pData = 0;
            Attachment* pAttachment = FindAttachment(this, ATTACHMENT_LEVELED_BASE);
            if (pAttachment) {
                if (pAttachment->m_pData) {
                    if (m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_LEVELED_CREATURE)
                        ((Reference*)pAttachment->m_pData)->SetLeveledBaseReference(0, true);
                    else ((Reference*)pAttachment->m_pData)->SetLeveledBaseReference(0, false);
                }
                UnlinkAttachment(this, pAttachment);
            }
        }
        break;
    default:
        return;
    }
    SetLeveledBaseReference(pReference);
}
