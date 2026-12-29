// TES3::Actor: finding and removing equipped items.
#include <game/actor.h>
#include <game/anim_group.h>
#include <game/armor.h>
#include <game/clothing.h>
#include <game/item_data.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/weapon.h>
#include <game/world_controller.h>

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

static inline void RemoveArmor(Actor* pActor, MobileActor* pMobile, int iSlot) {
    EquipmentStack* pStack = pActor->GetEquippedArmorBySlot(iSlot);
    if (pStack) pActor->UnequipItem(pStack->m_pObject, true, pMobile, true, pStack->m_pItemData);
}

static inline void RemoveClothing(Actor* pActor, MobileActor* pMobile, int iSlot) {
    EquipmentStack* pStack = pActor->GetEquippedClothingBySlot(iSlot);
    if (pStack) pActor->UnequipItem(pStack->m_pObject, true, pMobile, true, pStack->m_pItemData);
}

// The stack exchanged with the last entry becomes the next swap's starting point.
static inline void MoveClothingLast(Actor* pActor, EquipmentStack*& rpStack, int iSlot) {
    for (IteratedList::Node* p = pActor->m_kEquipment.GetFirst(); p; p = pActor->m_kEquipment.GetNext()) {
        EquipmentStack* pClothing = (EquipmentStack*)p->m_pData;
        if (pClothing->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING
            && ((Clothing*)pClothing->m_pObject)->m_cSlot == iSlot) {
            if (rpStack != pClothing) {
                pActor->m_kEquipment.SwapData(rpStack, pClothing);
                rpStack = pClothing;
            }
            break;
        }
    }
}

// This extra inline level leaves SetSize and SetAt out of line in AddFirstEmpty.
static inline void AddItemData(ItemDataArray* pArray, ItemData* const& rpData) {
    pArray->AddFirstEmpty(rpData);
}

BaseObject* Actor::EquipItem(BaseObject* pObject, ItemData* pItemData, EquipmentStack** ppStack, MobileActor* pMobile) {
    bool bRing = false;
    BaseObject* pDisplaced = 0;
    bool bCheckLight = true;
    bool bCreateData = true;
    bool bUpdateActor = false;
    if (pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING && ((Clothing*)pObject)->m_cSlot == CLOTHING_SLOT_RING) {
        bRing = true;
        bUpdateActor = false;
    } else {
        for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
            EquipmentStack* pOld = (EquipmentStack*)p->m_pData;
            if (pOld->m_pObject == pObject) {
                if (pOld->m_pItemData == pItemData) return 0;
                pDisplaced = pOld->m_pObject;
                UnequipItem(pObject, true, pMobile, false, pItemData);
                break;
            }
        }
    }

    switch (pObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_CLOTHING:
        if (bRing) {
            int iCount = 0;
            int iSlot = ((Clothing*)pObject)->m_cSlot;
            EquipmentStack* pFirst = 0;
            for (IteratedList::Node* p = m_kEquipment.GetFirst(); p; p = m_kEquipment.GetNext()) {
                EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
                if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING
                    && ((Clothing*)pStack->m_pObject)->m_cSlot == iSlot) {
                    iCount++;
                    if (!pFirst) pFirst = pStack;
                }
            }
            if (pFirst && iCount == 2) {
                pDisplaced = pFirst->m_pObject;
                UnequipItem(pFirst->m_pObject, true, pMobile, true, pFirst->m_pItemData);
            }
        } else {
            // The original tests both inequalities with OR and can call GetType twice.
            if (pObject->GetType() != CLOTHING_SLOT_AMULET || pObject->GetType() != CLOTHING_SLOT_RING) {
                bUpdateActor = true;
            }
            EquipmentStack* pOld = GetEquippedClothingBySlot(((Clothing*)pObject)->m_cSlot);
            if (pOld) {
                pDisplaced = pOld->m_pObject;
                UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
            }
            switch (((Clothing*)pObject)->m_cSlot) {
            case CLOTHING_SLOT_SHOES:
                RemoveArmor(this, pMobile, ARMOR_SLOT_BOOTS);
                break;
            case CLOTHING_SLOT_RIGHT_GLOVE:
                RemoveArmor(this, pMobile, ARMOR_SLOT_RIGHT_GAUNTLET);
                RemoveArmor(this, pMobile, ARMOR_SLOT_RIGHT_BRACER);
                break;
            case CLOTHING_SLOT_LEFT_GLOVE:
                RemoveArmor(this, pMobile, ARMOR_SLOT_LEFT_GAUNTLET);
                RemoveArmor(this, pMobile, ARMOR_SLOT_LEFT_BRACER);
                break;
            }
        }
        break;
    case OBJECT_TYPE_AMMO: {
        bCreateData = false;
        EquipmentStack* pOld = GetEquippedAmmo();
        if (pOld) {
            pDisplaced = pOld->m_pObject;
            UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
        }
        break;
    }
    case OBJECT_TYPE_WEAPON: {
        if (((Weapon*)pObject)->m_cWeaponType >= WEAPON_TYPE_THROWN) bCreateData = false;
        EquipmentStack* pOld = GetEquippedWeapon();
        if (pOld) {
            pDisplaced = pOld->m_pObject;
            if (this == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
                g_pWorldController->GetMobilePlayer()->UnreadyWeapon();
            }
            if (pMobile && pMobile->m_pReadiedWeapon && pMobile->m_pReadiedWeapon->m_pObject != pObject) {
                pMobile->SetReadiedWeapon(0);
            }
            UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
        }
        unsigned char ucGroup = g_aucWeaponTypeAnimationGroups[((Weapon*)pObject)->m_cWeaponType];
        if (ucGroup < ANIM_GROUP_THROW_WEAPON || ucGroup > ANIM_GROUP_WEAPON_ONE_HAND) goto removeLight;
        // Fall through to the tool check for one-handed weapons.
    }
    case OBJECT_TYPE_PROBE:
    case OBJECT_TYPE_LOCKPICK: {
        EquipmentStack* pOld = GetEquippedWeapon();
        if (pOld) {
            pDisplaced = pOld->m_pObject;
            if (this == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
                g_pWorldController->GetMobilePlayer()->UnreadyWeapon();
            }
            if (pMobile && pMobile->m_pReadiedWeapon && pMobile->m_pReadiedWeapon->m_pObject != pOld->m_pObject) {
                pMobile->SetReadiedWeapon(0);
            }
            UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
        }
        break;
    }
    case OBJECT_TYPE_ARMOR: {
        bUpdateActor = true;
        EquipmentStack* pOld;
        pOld = GetEquippedArmorBySlot(((Armor*)pObject)->m_iSlot);
        if (pOld) {
            pDisplaced = pOld->m_pObject;
            UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
        }
        switch (((Armor*)pObject)->m_iSlot) {
        case ARMOR_SLOT_SHIELD:
            bUpdateActor = false;
        removeShield:
            pOld = GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
            if (pOld) {
                pDisplaced = pOld->m_pObject;
                if (pMobile && pMobile->m_pReadiedShield && pMobile->m_pReadiedShield->m_pObject != pObject) {
                    pMobile->m_pReference->UpdateShield();
                }
                UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
            }
            pOld = GetEquippedWeapon();
            if (pOld && pOld->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                Weapon* pWeapon = (Weapon*)pOld->m_pObject;
                unsigned char ucGroup = g_aucWeaponTypeAnimationGroups[pWeapon->m_cWeaponType];
                if (ucGroup < ANIM_GROUP_THROW_WEAPON || ucGroup > ANIM_GROUP_WEAPON_ONE_HAND) {
                    pDisplaced = pWeapon;
                    if (this == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
                        g_pWorldController->GetMobilePlayer()->UnreadyWeapon();
                        g_pWorldController->GetMobilePlayer()->SetReadiedWeapon(0);
                    }
                    if (pMobile && pMobile->m_pReadiedWeapon && pMobile->m_pReadiedWeapon->m_pObject != pObject) {
                        pMobile->SetReadiedWeapon(0);
                    }
                    UnequipItem(pOld->m_pObject, true, pMobile, true, pOld->m_pItemData);
                }
            }
            // A light checks the shield after the torch. A shield checks the torch once.
            if (!bCheckLight) break;
            bCheckLight = false;
        removeLight:
            pOld = GetEquippedLight();
            if (pOld) {
                pDisplaced = pOld->m_pObject;
                if (pMobile && pMobile->m_pTorchSlot && pMobile->m_pTorchSlot->m_pObject != pObject) {
                    pMobile->m_pReference->UpdateShield();
                }
                UnequipItem(pOld->m_pObject, true, pMobile, false, pOld->m_pItemData);
            }
            if (bCheckLight && pObject->m_kObjectType.Get() == OBJECT_TYPE_LIGHT) goto removeShield;
            break;
        case ARMOR_SLOT_RIGHT_GAUNTLET:
        case ARMOR_SLOT_RIGHT_BRACER:
            RemoveClothing(this, pMobile, CLOTHING_SLOT_RIGHT_GLOVE);
            RemoveArmor(this, pMobile, ARMOR_SLOT_RIGHT_GAUNTLET);
            RemoveArmor(this, pMobile, ARMOR_SLOT_RIGHT_BRACER);
            break;
        case ARMOR_SLOT_LEFT_GAUNTLET:
        case ARMOR_SLOT_LEFT_BRACER:
            RemoveClothing(this, pMobile, CLOTHING_SLOT_LEFT_GLOVE);
            RemoveArmor(this, pMobile, ARMOR_SLOT_LEFT_GAUNTLET);
            RemoveArmor(this, pMobile, ARMOR_SLOT_LEFT_BRACER);
            break;
        case ARMOR_SLOT_BOOTS:
            RemoveClothing(this, pMobile, CLOTHING_SLOT_SHOES);
            break;
        }
        break;
    }
    case OBJECT_TYPE_LIGHT:
        goto removeLight;
    }

    if (!pItemData && bCreateData) {
        ItemStack* pItem = m_kInventory.FindItemStack(pObject);
        pItemData = CreateItemData(pObject);
        if (pItemData) {
            if (!pItem->m_pVariables) pItem->m_pVariables = new ItemDataArray;
            AddItemData(pItem->m_pVariables, pItemData);
        }
    }

    EquipmentStack* pStack = new EquipmentStack;
    pStack->m_pObject = pObject;
    pStack->m_pItemData = pItemData;
    m_kEquipment.AddTail(pStack);
    if (bUpdateActor && pMobile) pMobile->m_uiActorFlags |= 0x80000000;
    if (pStack->m_pObject->GetEnchantment() && pStack->m_pObject->GetEnchantment()->m_ucCastType == ENCHANTMENT_CAST_CONSTANT) {
        MagicSourceCombo* pCombo = new MagicSourceCombo;
        pCombo->m_ucSourceType = MAGIC_SOURCE_ENCHANTMENT;
        pCombo->m_pEnchantment = pStack->m_pObject->GetEnchantment();
        g_pWorldController->m_pMagicInstanceController->ActivateSpell((Reference*)m_pReferenceToThis, pStack, pCombo);
        delete pCombo;
    }
    if (ppStack) *ppStack = pStack;

    // Keep the skirt and robe at the end of the equipment list.
    if (pObject->m_kObjectType.Get() != OBJECT_TYPE_CLOTHING || ((Clothing*)pObject)->m_cSlot != CLOTHING_SLOT_SKIRT) {
        MoveClothingLast(this, pStack, CLOTHING_SLOT_SKIRT);
    }
    MoveClothingLast(this, pStack, CLOTHING_SLOT_ROBE);
    if (pMobile) pMobile->UpdateOffhand();
    return pDisplaced;
}
