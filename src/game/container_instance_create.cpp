// The instances that placed containers get of their own.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/container.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/util.h>

static inline bool HasEmptyInventory(Reference* pReference) { return (pReference->m_uiObjectFlags >> 13) & 1; }

inline ContainerInstance::ContainerInstance(Container* pContainer, Reference* pReference) {
    m_pContainer = pContainer;
    m_kObjectType.m_iType = OBJECT_TYPE_CONTAINER;
    CopyFromBaseActor(pContainer, HasEmptyInventory(pReference));
    m_pReferenceToThis = pReference;
}

// The random numbers start from the reference's model, so that the leveled
// lists give OnCloseInventory the same items again.
void Container::InitializeReference(Reference* pReference) {   // 0x004a41b0
    if (GetCloneShared()) {
        ContainerInstance* pInstance = new ContainerInstance(this, pReference);
        m_iCloneCount++;
        ResetReferenceToContainer(pInstance, pReference);
        pReference->m_pBaseObject = pInstance;
        pInstance->m_pReferenceToThis = pReference;
        g_pDataHandler->m_pNonDynamicData->m_pObjects->PushBack((Reference*)pInstance);
        ObjectMapContainer* pObjectsById = g_pDataHandler->m_pNonDynamicData->m_pAllObjectsById;
        pObjectsById->Add(pInstance->GetObjectID(), pInstance);
        if (!HasEmptyInventory(pReference)) {
            TES3_Rand((unsigned int)(NiNode*)pReference->m_spSceneNode);
            if (pReference) pInstance->m_kInventory.ResolveLeveledLists((MobileActor*)pReference->GetAttachedMobileObject());
            else pInstance->m_kInventory.ResolveLeveledLists(0);
        }
        pReference->SetEmptyInventory(false);
    }
}

// The same ID as Actor::SetCloneID makes.
static inline void MakeCloneID(char* pcID, char* pcNumber, Actor* pBase, unsigned int uiNumber) {
    strcpy(pcID, pBase->GetObjectID());
    if (strlen(pcID) > 23) memset(pcID + 23, 0, 8);
    sprintf(pcNumber, "%08X", uiNumber);
    strcat(pcID, pcNumber);
}

// Every instance gets the item too.
void Container::AddItem(BaseObject* pItem, int iCount, int iUnknown) {   // 0x004a42d0
    if (GetCloneShared() && m_iCloneCount) {
        char* pcID = g_kThreadSafeStringBuffer.Get();
        char* pcNumber = g_kThreadSafeStringBuffer.GetSecondary();
        for (unsigned int i = 0; i < (unsigned int)m_iCloneCount; i++) {
            MakeCloneID(pcID, pcNumber, this, i);
            Reference* pReference = g_pDataHandler->m_pNonDynamicData->FindFirstInstanceOfObjectId(pcID);
            if (pReference) ((Actor*)pReference->m_pBaseObject)->AddItem(pItem, iCount, iUnknown);
        }
    }
    AddToInventory(pItem, iCount, iUnknown);
}

// An instance that still holds what its base record gives is dropped again.
void ContainerInstance::OnCloseInventory(Reference* pReference, int iUnused) {   // 0x004a4460
    if (!GetCloneShared()) {
        bool bChanged = false;
        IteratedList* pItems = GetItemStacks();
        Inventory* pOriginal = new Inventory;
        pOriginal->CopyFrom(&m_pContainer->m_kInventory);
        TES3_Rand((unsigned int)(NiNode*)pReference->m_spSceneNode);
        if (pReference) pOriginal->ResolveLeveledLists((MobileActor*)pReference->GetAttachedMobileObject());
        else pOriginal->ResolveLeveledLists(0);
        pOriginal->Sort();
        pReference->SetEmptyInventory(false);
        if (pItems->m_uiCount != pOriginal->m_kItemStacks.m_uiCount) {
            bChanged = true;
        } else {
            int iIndex = 0;
            IteratedList::Node* pNode = pItems->GetFirst();
            while (pNode) {
                ItemStack* pStack = (ItemStack*)pNode->m_pData;
                ItemStack* pOther = (ItemStack*)pOriginal->m_kItemStacks.GetAt(iIndex)->m_pData;
                if (pStack->m_pObject != pOther->m_pObject || pStack->m_iCount != pOther->m_iCount) {
                    bChanged = true;
                    break;
                }
                if (pStack->m_pVariables && pOther->m_pVariables) {
                    for (int i = 0; i < abs(pStack->m_iCount); i++) {
                        ItemData* pFirst = pStack->m_pVariables->m_pData[i];
                        ItemData* pSecond = pOther->m_pVariables->m_pData[i];
                        // Each test sets the flag itself: that keeps it in a register.
                        if (!pFirst) {
                            if (pSecond) bChanged = true;
                        } else if (!pSecond) bChanged = true;
                        else if (pFirst->m_iCondition != pSecond->m_iCondition) bChanged = true;
                        else if (pFirst->m_pOwner != pSecond->m_pOwner) bChanged = true;
                        else if (pFirst->m_pRequirement != pSecond->m_pRequirement) bChanged = true;
                        else if (pFirst->m_fCharge != pSecond->m_fCharge) bChanged = true;
                    }
                }
                if (bChanged) break;
                pNode = pItems->GetNext();
                iIndex++;
                if (!pNode) break;
            }
        }
        delete pOriginal;
        if (bChanged) {
            if (pItems->m_uiCount == 0) {
                pReference->SetEmptyInventory(true);
                pReference->SetObjectModified(true);
                if (!GetModified()) goto Drop;
                return;
            }
            SetObjectModified(true);
            pReference->SetObjectModified(true);
            return;
        }
Drop:
        ResetReferenceToContainer(m_pContainer, pReference);
        g_pDataHandler->m_pNonDynamicData->m_pObjects->Remove((Reference*)this);
        ObjectMapContainer* pObjectsById = g_pDataHandler->m_pNonDynamicData->m_pAllObjectsById;
        pObjectsById->Remove(GetObjectID());
        if (m_pContainer->m_iCloneCount == m_iCloneCount + 1) m_pContainer->m_iCloneCount = m_iCloneCount;
        pReference->m_pBaseObject = m_pContainer;
        delete this;
    }
}
