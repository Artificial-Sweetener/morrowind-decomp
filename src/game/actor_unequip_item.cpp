// TES3::Actor: remove an equipped item and release the effects it supplied.
#include <string.h>
#include <game/actor.h>
#include <game/armor.h>
#include <game/clothing.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuContents_extra;
extern UI_ID g_idMenuBarter_extra;
extern UI_ID g_idMenuInventory_extra;
void UI_SetMultiFillBar(int iCurrent, int iMax, float fRed, float fGreen, float fBlue);
void UpdateInventoryCharacterImage(int iForce);
void UI_MagicMenu_UpdateEnchantedItemSelection();

static inline bool IsSettingObject(BaseObject* pObject, int iSetting) {
    return _stricmp(pObject->GetObjectID(), (const char*)g_pWorldController->GetGameSettingValue(iSetting)) == 0;
}

EquipmentStack* Actor::UnequipItem(BaseObject* pObject, bool bDeleteStack, MobileActor* pMobile,
                                   bool bUpdateGUI, ItemData* pItemData) {
    if (pMobile && pObject->m_kObjectType.Get() == OBJECT_TYPE_LIGHT && pObject->GetSound()) {
        if (pMobile == g_pWorldController->GetMobilePlayer()) {
            Reference* pRef = g_pWorldController->GetMobilePlayer()->m_pReference;
            g_pDataHandler->RemoveSound(pObject->GetSound(), pRef);
            Reference* pFirstPerson = g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference;
            g_pDataHandler->RemoveSound(pObject->GetSound(), pFirstPerson);
        } else {
            Reference* pRef = pMobile->m_pReference;
            g_pDataHandler->RemoveSound(pObject->GetSound(), pRef);
        }
    }

    EquipmentStack* pStack;
    IteratedList::Node* p = m_kEquipment.GetFirst();
    // The empty-list exit also changes VC6's register choices in the model update.
    if (!p) return 0;
    for (; p; p = m_kEquipment.GetNext()) {
        pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject == pObject && (!pItemData || pItemData == pStack->m_pItemData)) goto found;
    }
    return 0;
found:

    if (pMobile) {
        EquipmentStack* pCurrent = &pMobile->m_kCurrentEnchantedItem;
        if (pCurrent && pCurrent->m_pObject == pStack->m_pObject) {
            pMobile->SetCurrentMagicFromEquipmentStack(0);
            UI_DeselectMagic();
        }
        if (pMobile->m_pReadiedWeapon == pStack) {
            pMobile->SetReadiedWeapon(0);
            if (pMobile == g_pWorldController->GetMobilePlayer()) {
                UI_SetCurrentMagicIcon(0);
                UI_SetMultiFillBar(1, 1, 1.0f, 0.5f, 0.5f);
            }
        }
        if (pMobile->m_pReadiedAmmo == pStack) pMobile->m_pReadiedAmmo = 0;
        else if (pMobile->m_pTorchSlot == pStack) pMobile->SetTorchSlot(0);
        else if (pMobile->m_pReadiedShield == pStack) pMobile->m_pReadiedShield = 0;
    }

    Enchantment* pEnchantment = pObject->GetEnchantment();
    if (pEnchantment && pEnchantment->m_ucCastType == ENCHANTMENT_CAST_CONSTANT) {
        g_pWorldController->m_pMagicInstanceController->RetireItemConstantEffect(pStack->m_pItemData);
    }
    if (IsActorInstance()) {
        Reference* pReference = (Reference*)m_pReferenceToThis;
        switch (pObject->m_kObjectType.Get()) {
        case OBJECT_TYPE_AMMO:
            if (pMobile && pMobile->m_kActionData.m_pNockedProjectile) {
                delete pMobile->m_kActionData.m_pNockedProjectile;
                pMobile->m_kActionData.m_pNockedProjectile = 0;
            }
            break;
        case OBJECT_TYPE_ARMOR:
            if (((Armor*)pObject)->m_iSlot != ARMOR_SLOT_SHIELD) goto updateActor;
            // A shield and a carried light share the same update.
        case OBJECT_TYPE_LIGHT:
            pReference->UpdateShield();
            break;
        case OBJECT_TYPE_CLOTHING:
            if (((Clothing*)pObject)->m_cSlot == CLOTHING_SLOT_RING || ((Clothing*)pObject)->m_cSlot == CLOTHING_SLOT_AMULET) break;
        updateActor:
            if (pMobile) pMobile->m_uiActorFlags |= 0x80000000;
            break;
        case OBJECT_TYPE_WEAPON:
            pReference->DetachWeaponNodes(true);
            break;
        }
    }

    InventoryTile* pTile;
    if (g_pWorldController->GetMobilePlayer() && this == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
        pTile = g_pWorldController->m_pInventoryData->FindTile(pStack->m_pObject);
        if (!pTile) goto refresh;
        pTile->m_uiFlags = 1;
        if (pTile->m_bIsBoundItem) goto refresh;
    } else {
        if (IsSettingObject(pStack->m_pObject, GMST_sMagicBoundDaggerID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundLongswordID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundMaceID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundBattleAxeID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundSpearID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundLongbowID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundCuirassID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundHelmID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundBootsID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundShieldID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundLeftGauntletID)
            || IsSettingObject(pStack->m_pObject, GMST_sMagicBoundRightGauntletID)) goto refresh;
    }

    pTile = g_pWorldController->m_pInventoryData->FindTileForItem(pStack->m_pObject, pStack->m_pItemData, TILE_TYPE_INVENTORY);
    if (pTile && pTile->m_pItemData && pTile->m_pItemData->m_pScript) {
        int iIndex;
        if (((Script*)pTile->m_pItemData->m_pScript)->GetLocalVarIndexAndType("OnPCEquip", &iIndex) == 's') {
            pTile->m_pItemData->m_pVariables->m_psShortValues[iIndex] = 0;
        }
    }
    if (pStack->m_pItemData && IsItemDataStackable(pStack->m_pItemData, pStack->m_pObject, false)) {
        int iMenu = 0;
        if (!pTile) {
            pTile = g_pWorldController->m_pInventoryData->FindTileForItem(pStack->m_pObject, pStack->m_pItemData, 4);
            iMenu = 1;
            if (!pTile) {
                pTile = g_pWorldController->m_pInventoryData->FindTileForItem(pStack->m_pObject, pStack->m_pItemData, TILE_TYPE_BARTER);
                iMenu = 2;
            }
        }
        if (pTile) {
            pTile->SetItemData(0);
            if (pTile->m_pElement) {
                if (iMenu == 1) {
                    PropertyValue kNone;
                    kNone.m_iInteger = UI_PROPERTY_NULL;
                    pTile->m_pElement->SetProperty((Property)(unsigned short)g_idMenuContents_extra, kNone, 0x10);
                } else if (iMenu == 2) {
                    PropertyValue kNone;
                    kNone.m_iInteger = UI_PROPERTY_NULL;
                    pTile->m_pElement->SetProperty((Property)(unsigned short)g_idMenuBarter_extra, kNone, 0x10);
                } else {
                    PropertyValue kNone;
                    kNone.m_iInteger = UI_PROPERTY_NULL;
                    pTile->m_pElement->SetProperty((Property)(unsigned short)g_idMenuInventory_extra, kNone, 0x10);
                }
            }
        }
        m_kInventory.DeleteItemData(pStack->m_pObject, pStack->m_pItemData);
    }
refresh:
    if (bUpdateGUI && g_pWorldController->GetMobilePlayer() && this == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
        UI_UpdateInventoryTiles();
        UI_UpdateInventoryWindowTitle();
        UpdateInventoryCharacterImage(0);
        UI_MagicMenu_UpdateEnchantedItemSelection();
    }
    m_kEquipment.RemoveData(pStack);
    if (pMobile && pMobile->m_cActorType == ACTOR_TYPE_PLAYER) pMobile->UpdateOffhand();
    if (bDeleteStack) {
        delete pStack;
        pStack = 0;
    }
    return pStack;
}
