// MobilePlayer: paying the fine for one's crimes, with the stolen goods taken away
// (PayFine) or through the thieves guild (PayFineThief).
#include <string.h>
#include <game/actor.h>
#include <game/attack_state.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

MobileActor* UI_GetServiceActor();   // 0x005bfea0

static inline bool KeepsOwners(PhysicalObject* pObject) {
    return pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING || pObject->m_kObjectType.Get() == OBJECT_TYPE_LOCKPICK
        || pObject->m_kObjectType.Get() == OBJECT_TYPE_PROBE
        || (pObject->m_kObjectType.Get() == OBJECT_TYPE_MISC_ITEM && strcmp(pObject->GetObjectID(), "gold_001"))
        || pObject->m_kObjectType.Get() == OBJECT_TYPE_REPAIR_TOOL || pObject->m_kObjectType.Get() == OBJECT_TYPE_LIGHT;
}

static inline void ClearFlags(unsigned int& ruiFlags, unsigned int uiMask) { ruiFlags &= ~uiMask; }

// A getter, because the original's registers need one here.
static inline Reference* GetFirstPersonReferenceOf(MobilePlayer* pPlayer) { return pPlayer->m_pFirstPersonReference; }

// Moves everything the player stole to the nearest prison's chest, puts weapon
// and spell away, and forgets thefts from the owner concerned (see PayFineThief).
void MobilePlayer::PayFine() {   // 0x0056ae70
    UpdateCrimeGoldGlobals();
    Reference* pMarker;
    Reference* pContainer;
    g_pDataHandler->GetClosestPrisonReferences(&pMarker, &pContainer);
    IteratedList* pStacks = m_pNPCInstance->GetItemStacks();
    if (pContainer) {
        ((Actor*)pContainer->m_pBaseObject)->InitializeReference(pContainer);
        Actor* pChest = (Actor*)pContainer->m_pBaseObject;
        bool bUnequipped = false;
        for (IteratedList::Node* pNode = pStacks->GetFirst(); pNode; pNode = pStacks->GetNext()) {
            if (!pNode) break;   // tested twice in the original
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            if (pStack && ((PhysicalObject*)pStack->m_pObject)->GetStolenList()
                && ((PhysicalObject*)pStack->m_pObject)->GetStolenList()->m_uiCount) {
                int iCount = pStack->m_iCount;
                InventoryTile* pTile;
                while ((pTile = g_pWorldController->m_pInventoryData->FindTile(pStack->m_pObject)) != 0) {
                    bUnequipped = true;
                    m_pNPCInstance->UnequipItem(pStack->m_pObject, true, this, true, pTile->m_pItemData);
                }
                if (pStack->m_pVariables) {
                    int iDataCount = pStack->m_pVariables->m_uiSize;
                    for (int i = 0; i < iDataCount; i++) {
                        ItemData* pItemData = pStack->m_pVariables->m_pData[i];
                        pChest->m_kInventory.AddItem(0, pStack->m_pObject, 1, false, &pItemData);
                        m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, pItemData, 1, false);
                    }
                    if (iDataCount < iCount) {
                        pChest->m_kInventory.AddItem(0, pStack->m_pObject, pStack->m_iCount - iDataCount, false, 0);
                        m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, 0,
                                                                     pStack->m_iCount - iDataCount, false);
                    }
                } else {
                    pChest->m_kInventory.AddItem(0, pStack->m_pObject, pStack->m_iCount, false, 0);
                    m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, 0, pStack->m_iCount, false);
                }
            }
        }
        pChest->OnCloseInventory(pContainer, 0);
        LockData* pLock = pContainer->GetOrAddLockData();
        pLock->m_iLevel = 50;
        pLock->m_iLocked |= 1;
        m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
        m_kActionData.m_ucAnimGroupCurrentAction = 0xFF;
        m_kActionData.m_ucAnimGroupBlocking = 0xFF;
        m_kActionData.SetBlockingState(0);
        m_kActionData.SetAnimGroupStunEffect(0xFF);
        m_kActionData.SetPhysicalAttackType(0);
        ClearFlags(m_uiActorFlags, MOBILE_FLAG_SPELL_READIED);
        m_kActionData.m_fAttackSwing = 0.0f;
        m_kActionData.m_fSwingTimer = 0.0f;
        m_kActionData.m_fPhysicalDamage = 0.0f;
        UnreadyWeapon();
        m_bWeaponReady = false;
        m_bCastReady = false;
        if (bUnequipped) {
            g_pWorldController->GetMobilePlayer()->GetReference()->UpdateBipedParts();
            g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneNode()->Update(0.0f, false, true);
            g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->UpdateBipedParts();
            GetFirstPersonReferenceOf(g_pWorldController->GetMobilePlayer())
                ->GetSceneNode()->Update(0.0f, false, true);
        }
        g_pWorldController->m_pInventoryData->ClearIcons(TILE_TYPE_INVENTORY);
        g_pWorldController->m_pInventoryData->AddInventoryItems(&m_pNPCInstance->m_kInventory, TILE_TYPE_INVENTORY);
        UI_UpdateInventoryTiles();
    }
    EndCombatWithPlayer();
    PhysicalObject* pStolen = (PhysicalObject*)UI_GetBarterStolenObject();
    BaseObject* pOwner = (BaseObject*)UI_GetBarterNpcStolenFrom();
    ReferenceList* pObjects = g_pDataHandler->m_pNonDynamicData->m_pObjects;
    if (pStolen && pOwner && pOwner == *(BaseObject**)&m_afThisFrameDeltaPosition[1]) {
        pStolen->RemoveStolenFlag(pOwner);
        for (PhysicalObject* p = (PhysicalObject*)pObjects->GetHead(); p; p = (PhysicalObject*)pObjects->GetNext((Reference*)p)) {
            if (KeepsOwners(p)) p->RemoveStolenFlag(pOwner);
        }
        UI_ClearBarterNpcStolenFrom();
        UI_ClearBarterStolenObject();
    } else if (UI_GetServiceActor() && UI_GetServiceActor()->m_kActionData.m_pStolenFromFactionOrNPC) {
        UI_GetServiceActor();
        for (PhysicalObject* p = (PhysicalObject*)pObjects->GetHead(); p; p = (PhysicalObject*)pObjects->GetNext((Reference*)p)) {
            if (KeepsOwners(p)) p->RemoveStolenFlag(UI_GetServiceActor()->m_kActionData.m_pStolenFromFactionOrNPC);
        }
    }
}

// Forgets that things of some kinds were stolen from the owner concerned: the
// one of the object offered in the barter menu, or whoever the actor being
// spoken to says was robbed. Weapons, armour, books and the rest stay stolen.
// Original bug: the first case compares the owner with +0x6C of the player's
// mobile, which is part of its last movement. The NPC is at +0x6C of an
// NPCInstance.
void MobilePlayer::PayFineThief() {   // 0x0056b3a0
    EndCombatWithPlayer();
    PhysicalObject* pStolen = (PhysicalObject*)UI_GetBarterStolenObject();
    BaseObject* pOwner = (BaseObject*)UI_GetBarterNpcStolenFrom();
    ReferenceList* pObjects = g_pDataHandler->m_pNonDynamicData->m_pObjects;
    if (pStolen && pOwner && pOwner == *(BaseObject**)&m_afThisFrameDeltaPosition[1]) {
        pStolen->RemoveStolenFlag(pOwner);
        for (PhysicalObject* p = (PhysicalObject*)pObjects->GetHead(); p; p = (PhysicalObject*)pObjects->GetNext((Reference*)p)) {
            if (KeepsOwners(p)) p->RemoveStolenFlag(pOwner);
        }
        UI_ClearBarterNpcStolenFrom();
        UI_ClearBarterStolenObject();
    } else if (UI_GetServiceActor() && UI_GetServiceActor()->m_kActionData.m_pStolenFromFactionOrNPC) {
        UI_GetServiceActor();
        for (PhysicalObject* p = (PhysicalObject*)pObjects->GetHead(); p; p = (PhysicalObject*)pObjects->GetNext((Reference*)p)) {
            if (KeepsOwners(p)) p->RemoveStolenFlag(UI_GetServiceActor()->m_kActionData.m_pStolenFromFactionOrNPC);
        }
    }
}
