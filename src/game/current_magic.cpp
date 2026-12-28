// Choosing and clearing the current magic from an enchanted item, and using and
// dropping items.
#include <string.h>
#include <game/actor.h>
#include <game/alchemy.h>
#include <game/body_part_manager.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/mobile_actor_base.h>
#include <game/object_type.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiNode.h>

// SetCurrentMagicFromSourceCombo, inlined with a plain object.
inline void MobileActor::SetCurrentMagicFromObject(BaseObject* pSource) {
    if (!pSource) {
        memset(&m_kCurrentSpell, 0, sizeof(m_kCurrentSpell));
        return;
    }
    switch (pSource->m_kObjectType.Get()) {
    case OBJECT_TYPE_SPELL:
        m_kCurrentSpell.Set(pSource, MAGIC_SOURCE_SPELL);
        break;
    case OBJECT_TYPE_ENCHANTMENT:
        m_kCurrentSpell.Set(pSource, MAGIC_SOURCE_ENCHANTMENT);
        break;
    case OBJECT_TYPE_ALCHEMY:
        m_kCurrentSpell.Set(pSource, MAGIC_SOURCE_ALCHEMY);
        break;
    }
}

void MobileActor::SetCurrentMagicFromEquipmentStack(EquipmentStack* pStack) {   // 0x0052b2a0
    if (!pStack) {
        m_kCurrentEnchantedItem.m_pObject = 0;
        m_kCurrentEnchantedItem.m_pItemData = 0;
        if (this == g_pWorldController->GetMobilePlayer()) {
            Element* pMenu = UI_FindMenu(g_idMenuMagic);
            if (pMenu) {
                PropertyValue kNone;
                kNone.m_iInteger = 0;
                pMenu->SetProperty((Property)g_idMagicSelectedProperty, kNone, 1);
            }
        }
        return;
    }
    m_kCurrentEnchantedItem.m_pObject = pStack->m_pObject;
    m_kCurrentEnchantedItem.m_pItemData = pStack->m_pItemData;
    SetCurrentMagicFromObject(pStack->m_pObject->GetEnchantment());
}

// Drinks a potion, or equips an enchanted item and readies its magic. The
// potion's effects come from a nameless copy, and it is gone afterwards.
void MobileActor::UseItem(BaseObject* pObject, ItemData* pItemData) {   // 0x0052ccb0
    if (pObject->m_kObjectType.Get() == OBJECT_TYPE_ALCHEMY) {
        EquipmentStack kStack;
        Alchemy* pCopy = new Alchemy;
        pCopy->Copy(pObject, 0);
        pCopy->SetID(g_szEmptyString);
        g_pDataHandler->m_pNonDynamicData->AddNewObject(pCopy);
        kStack.m_pObject = pCopy;
        kStack.m_pItemData = pItemData;
        MagicSourceCombo* pSource = (MagicSourceCombo*)operator new(sizeof(MagicSourceCombo));
        pSource->m_ucSourceType = MAGIC_SOURCE_ALCHEMY;
        pSource->m_pGeneric = kStack.m_pObject;
        g_pWorldController->m_pMagicInstanceController->ActivateSpell(m_pReference, &kStack, pSource);
        GetActorBaseInline()->m_kInventory.RemoveItemCount(this, pObject, pItemData, 1, true);
        if (m_cActorType == ACTOR_TYPE_PLAYER) UI_UpdateInventoryWindowTitle();
        operator delete(pSource);
    } else if (pObject->m_kObjectType.Get() == OBJECT_TYPE_MISC_ITEM || pObject->m_kObjectType.Get() == OBJECT_TYPE_BOOK
        || pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON || pObject->m_kObjectType.Get() == OBJECT_TYPE_ARMOR
        || pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING) {
        if (pObject->GetEnchantment()) {
            EquipmentStack* pStack = GetActorBaseInline()->GetEquippedItem(pObject);
            if (!pStack) {
                GetActorBaseInline()->EquipItem(pObject, pItemData, 0, this);
                pStack = GetActorBaseInline()->GetEquippedItem(pObject);
            }
            SetCurrentMagicFromEquipmentStack(pStack);
        }
    }
}

// NiCamera's part that NetImmerse's own header does not declare yet.
class PickCamera {
public:
    // The ray through a pixel of the window.
    bool WindowPointToRay(int iX, int iY, NiPoint3& kOrigin, NiPoint3& kDirection);   // 0x006cda70
};

// Working name.
static inline void HideBodyFromPicking(bool bHide) {
    if (g_pWorldController->GetMobilePlayer()->Is3rdPerson()) {
        g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneGraphNode()->SetAppCulled(bHide);
    }
}

// Puts something from the inventory down where the camera looks, or at the
// actor's feet.
void MobileActor::DropItem(BaseObject* pItem, ItemData* pItemData, int iCount, bool bIgnoreItemData) {   // 0x0052c460
    NiPoint3 kDirection;
    kDirection.x = m_pReference->m_kOrientation.x;
    kDirection.y = m_pReference->m_kOrientation.y;
    kDirection.z = m_pReference->m_kOrientation.z;
    NiPoint3 kPosition = *GetReferencePosition();
    Reference* pHit = 0;
    HideBodyFromPicking(true);
    NiPoint3 kOrigin;
    ((PickCamera*)(NiCamera*)g_pWorldController->m_kWorldCamera.m_kCameraData.GetCamera())
        ->WindowPointToRay((int)(g_pWorldController->m_iViewWidth * 0.5f), (int)(g_pWorldController->m_iViewHeight * 0.5f), kOrigin, kDirection);
    MenuInputController* pInput = g_pWorldController->m_pMenuController->m_pMenuInputController;
    pInput->FindDropPoint((PhysicalObject*)pItem, &kOrigin, &kDirection,
        (float)g_pWorldController->GetGameSettingValue(GMST_iMaxActivateDist), &kPosition, &pHit);
    // The direction was the camera's; the item lies the way the actor faces.
    kDirection = m_pReference->m_kOrientation;
    HideBodyFromPicking(false);

    EquipmentStack* pEnchanted = &m_kCurrentEnchantedItem;
    if (pEnchanted && pEnchanted->m_pObject == pItem) {
        SetCurrentMagicFromEquipmentStack(0);
        SetCurrentMagicFromObject(0);
        m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
    }

    if (!m_pReference) return;
    Actor* pActor = (Actor*)m_pReference->m_pBaseObject;
    if (!pActor) return;
    bool bEquipped = bIgnoreItemData ? pActor->GetEquippedItem(pItem) != 0 : pActor->GetEquippedItemExact(pItem, pItemData) != 0;
    if (bEquipped) {
        if (IsItemDataStackable(pItemData, pItem, false)) pItemData = 0;
        pActor->UnequipItem(pItem, true, this, true, pItemData);
        if (m_cActorType) {
            ActiveBodyPart* pPart = ((BodyPartManager*)m_pReference->GetAttachedBodyPartManager())->GetActiveBodyPartForItem(pItem);
            if (pPart && pPart->m_pNode) m_pReference->UpdateBipedParts();
        }
    }
    pActor->GetInventory()->DropItem(this, pItem, pItemData, iCount, kPosition, kDirection, bIgnoreItemData);
}
