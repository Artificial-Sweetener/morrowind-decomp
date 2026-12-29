// MobileActor: the animation controller, equipping and the death script hook.
#include <game/mobile.h>
#include <game/actor.h>
#include <game/wearable_part.h>
#include <game/race.h>
#include <game/clothing.h>
#include <game/armor.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/object_type.h>

void MobileActor::SetAnimationController(ActorAnimationController* pController) {
    if (m_pActorAnimationController) {
        delete m_pActorAnimationController;
        m_pActorAnimationController = 0;
    }
    m_pActorAnimationController = pController;
}

static inline Actor* ActorOf(MobileActor* pMobile) {
    if (!pMobile->m_pReference) return 0;
    return (Actor*)pMobile->m_pReference->m_pBaseObject;
}

EquipmentStack* MobileActor::AddAndEquipItem(BaseObject* pObject, ItemData* pItemData, int iCount) {
    ActorOf(this)->m_kInventory.AddItem(this, pObject, iCount, false, &pItemData);
    EquipmentStack* pStack = 0;
    ActorOf(this)->EquipItem(pObject, pItemData, &pStack, this);
    if (m_cActorType == ACTOR_TYPE_PLAYER) UI_AddInventoryTile(pObject, pItemData, iCount);
    return pStack;
}

void MobileActor::SetAIPackage(AIPackageConfig* pConfig) {
    if (!m_pReference) return;
    Actor* pActor = (Actor*)m_pReference->m_pBaseObject;
    if (pActor && pActor->IsActorInstance()) pActor->SetAIPackage((int)pConfig, m_pReference);
}

// Actor flag 0x80000000 (no MWSE name).
static inline bool GetFlagBit31(MobileActor* pActor) { return (pActor->m_uiActorFlags >> 31) & 1; }

// The actor record behind a reference; null without one.
static inline Actor* GetActorOf(Reference* pReference) {
    BaseObject* pObject = pReference;
    if (pReference) pObject = pReference->m_pBaseObject;
    return (Actor*)pObject;
}

void MobileActor::WearItem(BaseObject* pItem, ItemData* pItemData, bool bAddItem, bool bUpdateGUI) {
    if (!GetActorOf(m_pReference)->m_kInventory.Contains(pItem)) {
        if (!bAddItem) return;
        GetActorOf(m_pReference)->m_kInventory.AddItem(this, pItem, 1, false, 0);
    }
    if (m_cActorType == ACTOR_TYPE_PLAYER) {
        if (!GetFlagBit31(this)) {
            UI_EquipInventoryItemToPlayer(pItem, pItemData);
        } else {
            ActorOf(this)->EquipItem(pItem, pItemData, 0, this);
        }
    } else {
        ActorOf(this)->EquipItem(pItem, pItemData, 0, this);
        switch (pItem->m_kObjectType.Get()) {
        case OBJECT_TYPE_CLOTHING: {
            signed char cSlot = ((Clothing*)pItem)->m_cSlot;
            if (cSlot >= 8 && cSlot <= 9) break;
            if (!GetFlagBit31(this)) m_pReference->UpdateBipedParts();
            break;
        }
        case OBJECT_TYPE_WEAPON:
            SetReadiedWeapon(ActorOf(this)->GetEquippedWeapon());
            break;
        case OBJECT_TYPE_ARMOR: {
            int iSlot = ((Armor*)pItem)->m_iSlot;
            EquipmentStack* pStack = ActorOf(this)->GetEquippedArmorBySlot(iSlot);
            switch (iSlot) {
            case ARMOR_SLOT_HELMET: {
                // The original starts with the update enabled, so even a beast race
                // exits the loop before checking the first part.
                bool bUpdate = true;
                bool bBeast = (ActorOf(this)->GetRace()->m_uiFlags >> 1) & 1;
                if (bBeast) {
                    for (int i = 0; i < 7 && !bUpdate; i++) {
                        if (((Armor*)pItem)->m_akParts[i].m_cPart == 0) bUpdate = false;
                    }
                }
                if (bUpdate && !GetFlagBit31(this)) m_pReference->UpdateBipedParts();
                break;
            }
            case ARMOR_SLOT_SHIELD:
                m_pReadiedShield = pStack;
                break;
            default:
                if (!GetFlagBit31(this)) m_pReference->UpdateBipedParts();
                break;
            }
            break;
        }
        }
    }
    UpdateOffhand();
}
