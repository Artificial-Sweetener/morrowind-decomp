// TES3::Actor: finding and removing equipped items.
#include <string.h>
#include <game/actor.h>
#include <game/armor.h>
#include <game/clothing.h>
#include <game/item_data.h>
#include <game/object_type.h>
#include <game/tes3_file.h>
#include <game/weapon.h>

void Actor::UnequipAllItems(MobileActor* pMobile) {
    if (pMobile) {
        while (m_kEquipment.m_uiCount) {
            EquipmentStack* pStack = (EquipmentStack*)m_kEquipment.GetFirst()->m_pData;
            UnequipItem(pStack->m_pObject, true, pMobile, true, pStack->m_pItemData);
        }
    } else {
        while (m_kEquipment.m_uiCount) {
            EquipmentStack* pStack = (EquipmentStack*)m_kEquipment.GetFirst()->m_pData;
            m_kEquipment.RemoveData(pStack);
            delete pStack;
        }
    }
}

EquipmentStack* Actor::GetEquippedItemExact(BaseObject* pObject, ItemData* pItemData) {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject == pObject && pStack->m_pItemData == pItemData) return pStack;
    }
    return 0;
}

bool Actor::IsItemDataEquipped(ItemData* pItemData) {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        if (((EquipmentStack*)p->m_pData)->m_pItemData == pItemData) return true;
    }
    return false;
}

EquipmentStack* Actor::GetEquippedItem(BaseObject* pObject) {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject == pObject) return pStack;
    }
    return 0;
}

EquipmentStack* Actor::GetEquippedClothingBySlot(int iSlot) {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING && ((Clothing*)pStack->m_pObject)->m_cSlot == iSlot) return pStack;
    }
    return 0;
}

EquipmentStack* Actor::GetEquippedArmorBySlot(int iSlot) {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_ARMOR && ((Armor*)pStack->m_pObject)->m_iSlot == iSlot) return pStack;
    }
    return 0;
}

EquipmentStack* Actor::GetEquippedWeapon() {
    for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        unsigned int uiType = pStack->m_pObject->m_kObjectType.Get();
        if (uiType == OBJECT_TYPE_PROBE || uiType == OBJECT_TYPE_LOCKPICK || uiType == OBJECT_TYPE_WEAPON) return pStack;
    }
    return 0;
}

EquipmentStack* Actor::GetEquippedAmmo() {
    for (IteratedList::Node* pNode = m_kEquipment.GetFirst(); pNode; pNode = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
        if (pStack->m_pObject->m_kObjectType.Get() == 'OMMA') return pStack;
    }
    return 0;
}

EquipmentStack* Actor::GetEquippedLight() {
    for (IteratedList::Node* pNode = m_kEquipment.GetFirst(); pNode; pNode = m_kEquipment.GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
        if (pStack->m_pObject->m_kObjectType.Get() == 'HGIL') return pStack;
    }
    return 0;
}

void UI_SortItemStacksByName(IteratedList* pStacks);   // 0x005dfc40

static inline EquipmentStack* GetStack(IteratedList::Node* pNode) { return (EquipmentStack*)pNode->m_pData; }

static inline void AddItemData(ItemDataArray* pArray, ItemData* const& rpItemData) { pArray->AddFirstEmpty(rpItemData); }

// Until this runs, a stack holds two positions: that of its item in the
// inventory, and that of its data among the item's data, or -1.
//
// A quirk of the original, kept as it is: the first ring is remembered but never
// used.
void Actor::ResolveEquipment(NonDynamicData* pData) {
    if (!&m_kInventory) return;
    IteratedList* pStacks = &m_kInventory.m_kItemStacks;
    if (!pStacks) return;
    IteratedList* pEquipment = &m_kEquipment;
    if (!pEquipment) return;
    bool bPlayer = false;
    if (!_stricmp(GetObjectID(), "PlayerSaveGame")) bPlayer = true;
    if (GetSourceMod() && GetSourceMod()->m_fVersion >= 1.2f && bPlayer) UI_SortItemStacksByName(pStacks);

    IteratedList::Node* p;
    for (p = pEquipment->GetFirst(); p; p = pEquipment->GetNext()) {
        EquipmentStack* pEquipped = GetStack(p);
        if (!pEquipped) continue;
        int iPosition = (int)pEquipped->m_pObject;
        IteratedList::Node* pNode = m_kInventory.m_kItemStacks.GetAt(iPosition);
        bool bNoData = false;
        if (pNode) {
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            switch (pStack->m_pObject->m_kObjectType.Get()) {
            case OBJECT_TYPE_AMMO:
            case OBJECT_TYPE_WEAPON:
                if (((Weapon*)pStack->m_pObject)->m_cWeaponType >= WEAPON_TYPE_THROWN) bNoData = true;
            case OBJECT_TYPE_ARMOR:
            case OBJECT_TYPE_PROBE:
            case OBJECT_TYPE_LOCKPICK:
            case OBJECT_TYPE_CLOTHING:
                break;
            default:
                delete pEquipped;
                pEquipment->RemoveNode(p);
                continue;
            }
            pEquipped->m_pObject = pStack->m_pObject;
            if ((int)pEquipped->m_pItemData >= 0 && pStack->m_pVariables) {
                pEquipped->m_pItemData = pStack->m_pVariables->m_pData[(int)pEquipped->m_pItemData];
            } else {
                pEquipped->m_pItemData = 0;
            }
            if (!pEquipped->m_pItemData && !bNoData) {
                pEquipped->m_pItemData = CreateItemData(pEquipped->m_pObject);
                if (pEquipped->m_pItemData) {
                    if (!pStack->m_pVariables) pStack->m_pVariables = new ItemDataArray;
                    AddItemData(pStack->m_pVariables, pEquipped->m_pItemData);
                }
            }
            continue;
        }
        delete pEquipped;
        pEquipment->RemoveNode(p);
    }

    // The same ammunition only once.
    IteratedList::Node* pLast = 0;
    for (p = pEquipment->GetFirst(); p; pLast = p, p = pEquipment->GetNext()) {
        EquipmentStack* pEquipped = GetStack(p);
        if (pEquipped->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_AMMO) {
            IteratedList::Node* pCursor = m_kEquipment.m_pCursor;
            for (IteratedList::Node* q = pEquipment->GetFirst(); q; q = pEquipment->GetNext()) {
                if (q != p) {
                    EquipmentStack* pOther = GetStack(q);
                    if (pOther->m_pObject == pEquipped->m_pObject) {
                        delete pOther;
                        pEquipment->RemoveNode(q);
                    }
                }
            }
            m_kEquipment.m_pCursor = pCursor;
        }
    }

    // The player wears one item in each slot, the first, and two rings.
    IteratedList::Node* pFirst = pEquipment->GetFirst();
    if (!bPlayer) return;
    if (!pLast) return;
    for (IteratedList::Node* pNode = pLast; pNode != pFirst;) {
        IteratedList::Node* pPrev = pNode->m_pPrev;
        EquipmentStack* pEquipped = GetStack(pNode);
        EquipmentStack* pWorn = 0;
        switch (pEquipped->m_pObject->m_kObjectType.Get()) {
        case OBJECT_TYPE_ARMOR:
            pWorn = GetEquippedArmorBySlot(((Armor*)pEquipped->m_pObject)->m_iSlot);
            break;
        case OBJECT_TYPE_AMMO:
            pWorn = GetEquippedAmmo();
            break;
        case OBJECT_TYPE_WEAPON:
            pWorn = GetEquippedWeapon();
            break;
        case OBJECT_TYPE_CLOTHING: {
            int iSlot = ((Clothing*)pEquipped->m_pObject)->m_cSlot;
            if (iSlot == CLOTHING_SLOT_RING) {
                int iRings = 0;
                EquipmentStack* pFirstRing = 0;
                for (IteratedList::Node* q = pEquipment->GetFirst(); q; q = pEquipment->GetNext()) {
                    EquipmentStack* pOther = GetStack(q);
                    if (pOther->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING
                        && ((Clothing*)pOther->m_pObject)->m_cSlot == CLOTHING_SLOT_RING) {
                        iRings++;
                        if (!pFirstRing) pFirstRing = pOther;
                    }
                }
                if (iRings <= 2) pWorn = pEquipped;
            } else {
                pWorn = GetEquippedClothingBySlot(iSlot);
            }
            break;
        }
        }
        if (pWorn != pEquipped) {
            delete pEquipped;
            pEquipment->RemoveNode(pNode);
        }
        pNode = pPrev;
    }
}
