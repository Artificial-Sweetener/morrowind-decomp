// Removing, sorting and creating inventory stacks. Kept apart from inventory.cpp
// because its functions call these.
#include <game/actor.h>
#include <game/armor.h>
#include <game/clothing.h>
#include <game/debug.h>
#include <game/inventory_gold.h>
#include <game/item_data.h>
#include <game/misc_item.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/weapon.h>
#include <game/world_controller.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Inventory::RemoveStack(ItemStack* pStack, bool bDelete) {
    if (!pStack) return;
    if (bDelete) m_kItemStacks.RemoveData(pStack);
    if (m_ucFlags & 1) {
        if (pStack->m_pVariables) {
            for (unsigned int i = 0; i < pStack->m_pVariables->m_uiSize; i++) {
                ItemData* pItemData = pStack->m_pVariables->Take(i);
                if (pItemData) delete pItemData;
            }
            delete pStack->m_pVariables;
        }
    } else {
        if (pStack->m_pVariables) {
            for (unsigned int i = 0; i < pStack->m_pVariables->m_uiSize; i++) {
                ItemData* pItemData = pStack->m_pVariables->Take(i);
                if (pItemData) {
                    if (pItemData->m_pOwner) free(pItemData->m_pOwner);
                    delete pItemData;
                }
            }
            delete pStack->m_pVariables;
        }
        if (pStack->m_pObject) free(pStack->m_pObject);
    }
    delete pStack;
}

void Inventory::Sort() {
    if (!(m_ucFlags & 1)) return;
    // Everything from pEnd on is already in place.
    IteratedList::Node* pEnd = 0;
    for (;;) {
        bool bSwapped = false;
        IteratedList::Node* pLast = 0;
        for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode != pEnd; pNode = m_kItemStacks.GetNext()) {
            IteratedList::Node* pNext = pNode->m_pNext;
            if (pNext) {
                ItemStack* pFirst = (ItemStack*)pNode->m_pData;
                ItemStack* pSecond = (ItemStack*)pNext->m_pData;
                if (pFirst && pSecond && CompareStacks(pFirst, pSecond) < 0) {
                    m_kItemStacks.SwapNodes(pNode, pNode->m_pNext);
                    bSwapped = true;
                }
                pLast = pNode->m_pNext;
            }
        }
        if (pLast && !pEnd) pEnd = pLast;
        if (!bSwapped) break;
        if (pEnd && pEnd->m_pPrev) pEnd = pEnd->m_pPrev;
    }
}

bool IsGold(PhysicalObject* pObject) {
    BaseObject* pBase = pObject;
    if (pBase->m_kObjectType.Get() == 'RFER') pBase = ((Reference*)pBase)->m_pBaseObject;
    if (pBase->m_kObjectType.Get() == 'CSIM') {
        for (int i = 0; i < 5; i++) {
            if (pBase == g_akGoldData[i].m_pObject) return true;
        }
    }
    return false;
}

void Inventory::AddItemWithCondition(MobileActor* pMobile, int iCondition, BaseObject* pObject) {
    ItemData* pItemData = new ItemData;
    pItemData->m_iSoul = iCondition;
    AddItem(pMobile, pObject, 1, false, &pItemData);
}

void Inventory::RemoveAll() {
    RemoveAllStacks();
}

void Inventory::DestroyAllItemData() {
    for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode; pNode = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        if (pStack && pStack->m_pVariables) {
            for (unsigned int i = 0; i < pStack->m_pVariables->m_uiSize; i++) {
                ItemData* pItemData = pStack->m_pVariables->m_pData[i];
                if (pItemData) {
                    delete pItemData;
                    pStack->m_pVariables->RemoveAt(i);
                }
            }
            delete pStack->m_pVariables;
            pStack->m_pVariables = 0;
        }
    }
}

// Negative when the second stack belongs before the first: weapons and
// ammunition, then armor, then clothing, then the rest by record type.
signed char Inventory::CompareStacks(ItemStack* pFirst, ItemStack* pSecond) {
    if (!(m_ucFlags & 1) || !pFirst || !pSecond) return 0;
    signed char cResult = 1;
    int iFirst = pFirst->m_pObject->m_kObjectType.Get();
    int iSecond = pSecond->m_pObject->m_kObjectType.Get();
    switch (iFirst) {
    case 'OMRA':
        switch (iSecond) {
        case 'OMRA': {
            int iA = ((Armor*)pFirst->m_pObject)->m_iSlot;
            int iB = ((Armor*)pSecond->m_pObject)->m_iSlot;
            if (iB > iA) cResult = -1;
            else if (iB == iA) cResult = 0;
            break;
        }
        case 'PAEW':
        case 'OMMA':
        case 'TOLC':
            cResult = -1;
            break;
        }
        break;
    case 'PAEW':
    case 'OMMA':
        switch (iSecond) {
        case 'PAEW':
        case 'OMMA': {
            int iA = ((Weapon*)pFirst->m_pObject)->m_cWeaponType;
            int iB = ((Weapon*)pSecond->m_pObject)->m_cWeaponType;
            if (iB > iA) cResult = -1;
            else if (iB == iA) cResult = 0;
            break;
        }
        }
        break;
    default:
        switch (iSecond) {
        case 'PAEW':
        case 'OMMA':
        case 'OMRA':
        case 'TOLC':
            cResult = -1;
            break;
        default:
            if (iSecond > iFirst) cResult = -1;
            else if (iSecond == iFirst) cResult = 0;
            break;
        }
        break;
    case 'TOLC':
        switch (iSecond) {
        case 'OMMA':
        case 'PAEW':
            cResult = -1;
            break;
        case 'TOLC': {
            int iA = ((Clothing*)pFirst->m_pObject)->m_cSlot;
            int iB = ((Clothing*)pSecond->m_pObject)->m_cSlot;
            if (iB > iA) cResult = -1;
            else if (iB == iA) cResult = 0;
            break;
        }
        }
        break;
    }
    return cResult;
}

static inline void AdjustStackCount(ItemStack* pStack, int& iCount, bool bReplace) {
    if (bReplace) {
        pStack->m_iCount = iCount;
    } else {
        // Restocking stacks keep their counts negative.
        if (iCount < 0) {
            if (pStack->m_iCount > 0) pStack->m_iCount = -pStack->m_iCount;
            iCount = -iCount;
        }
        if (pStack->m_iCount >= 0) pStack->m_iCount += iCount;
        else pStack->m_iCount -= iCount;
    }
}

static inline const char* ObjectID(BaseObject& rkObject) {
    return rkObject.GetObjectID();
}

static inline void AdjustEncumbrance(MobileActor* pMobile, BaseObject* pObject, int iCount) {
    if (pMobile) {
        Statistic* pEncumbrance = &pMobile->m_kEncumbrance;
        pEncumbrance->ModCurrentWithCaps(pObject->GetWeight() * iCount, false, false, false);
        if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
    }
}

static inline void RefreshEnchantedItems(Inventory* pInventory, ItemStack* pStack) {
    if (pStack->m_pObject->GetEnchantment() && g_pWorldController
        && g_pWorldController->GetMobilePlayer() && g_pWorldController->GetMobilePlayer()->m_pNPCInstance
        && pInventory == &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kInventory) {
        UI_UpdateContainerContents(1);
    }
}

static inline void AttachItemData(ItemStack* pStack, ItemData** ppItemData) {
    pStack->m_pVariables->AddFirstEmpty(*ppItemData);
}

// A nonempty list leaves the last stack on a miss. The caller checks the object again.
static inline ItemStack* FindLastOrMatching(IteratedList& rkList, BaseObject* pItem) {
    ItemStack* pStack;
    IteratedList::Node* pNode = rkList.GetFirst();
    if (!pNode) return 0;
    for (; pNode; pNode = rkList.GetNext()) {
        pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pItem) break;
    }
    return pStack;
}

// Return the resulting stack count, or zero for a rejected object type.
int Inventory::AddItem(MobileActor* pMobile, BaseObject* pObject, int iCount, bool bReplace, ItemData** ppItemData) {
    AdjustEncumbrance(pMobile, pObject, iCount);
    switch (pObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_REFERENCE:
    case OBJECT_TYPE_CREATURE:
    case OBJECT_TYPE_LEVELED_CREATURE:
    case OBJECT_TYPE_ACTIVATOR:
    case OBJECT_TYPE_SPELL:
    case OBJECT_TYPE_ENCHANTMENT:
    case OBJECT_TYPE_CONTAINER:
    case OBJECT_TYPE_DOOR:
    case OBJECT_TYPE_STATIC:
    case OBJECT_TYPE_BODY_PART:
    case OBJECT_TYPE_NPC:
        return 0;
    }

    BaseObject* pItem = pObject;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    sprintf(pcBuffer, "%s", pObject->GetObjectID());
    if (!_strnicmp(pcBuffer, "Gold_", 5)) {
        BaseObject* pGold = g_pGoldItem;
        for (int i = 1; i < 5; ++i) {
            if (!_stricmp(pcBuffer, g_akGoldPiles[i].m_pcID)) {
                pItem = pGold;
                goto addItem;
            }
        }
        if (pObject != pGold)
            ReportWarning("Did you add a new type of gold?\r\nIt needs to be added to the TES3Container.cpp file.\r\n");
    }
addItem:
    m_ucFlags |= 1;
    ItemStack* pMatch = FindLastOrMatching(m_kItemStacks, pItem);
    ItemStack* pStack;
    if (pMatch && pMatch->m_pObject == pItem) {
        AdjustStackCount(pMatch, iCount, bReplace);
        pStack = pMatch;
    } else {
        char* pcName = g_kThreadSafeStringBuffer.Get();
        sprintf(pcName, "containerObj %s", ObjectID(*pItem));
        g_pcAnimGroupListName = pcName;
        pStack = new ItemStack;
        pStack->m_iCount = iCount;
        pStack->m_pObject = pItem;
        pStack->m_pVariables = 0;
        if (pMobile == g_pWorldController->GetMobilePlayer() && pItem->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
            if (!g_kPlayerWeapons.Contains(pStack)) g_kPlayerWeapons.AddTail(pStack);
        }
        m_kItemStacks.AddTail(pStack);
    }
    // Replacing the count here leaves the existing data in place.
    if (ppItemData && *ppItemData) {
        if (!pStack->m_pVariables) pStack->m_pVariables = new ItemDataArray;
        if (pStack->m_pVariables) AttachItemData(pStack, ppItemData);
    }
    Sort();
    if (!GetFlagBit(1) || !GetFlagBit(2)) UpdateContentFlags();
    RefreshEnchantedItems(this, pStack);
    if (pMobile) UpdateInternalLight(pMobile);
    return pStack->m_iCount;
}
