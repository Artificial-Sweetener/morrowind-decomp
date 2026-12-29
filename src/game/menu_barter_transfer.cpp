// Moving the traded items when a trade is accepted. Function names are working
// names.
#include <stdlib.h>
#include <game/actor.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuBarter_Container;              // 0x007d2822
MobileActor* UI_GetServiceActor();                  // 0x005bfea0
void UI_UpdateWeightBar();                          // 0x005cd1b0

#define PLAYER ((MobileActor*)g_pWorldController->GetMobilePlayer())

static inline Actor* GetActorOf(MobileActor* pMobile) { return ((MobileNPC*)pMobile)->m_pNPCInstance; }
static inline int GetObjectType(BaseObject* pObject) { return pObject->m_kObjectType.Get(); }

static inline void ClearOwner(ItemData* pItemData) {
    if (pItemData) {
        pItemData->m_pOwner = 0;
        pItemData->m_pRequirement = 0;
    }
}

// Hands the player what they bought and the merchant what was sold, then lists
// the player's items again. A bought item can come from several places: the
// merchant and their containers, or a reference in the world.
bool UI_TransferBarterItems() {   // 0x005a6170
    Element* pMenu = UI_FindMenu(g_idMenuBarter);
    if (pMenu) {
        for (InventoryTile** ppTile = g_pWorldController->m_pInventoryData->m_vecTiles.begin();
             ppTile != g_pWorldController->m_pInventoryData->m_vecTiles.end(); ppTile++) {
            InventoryTile* pTile = *ppTile;
            if (pTile->m_uiFlags != TILE_FLAGS_BARTERED) continue;
            IteratedList* pSources = pTile->m_pUnknown08;
            IteratedList::Node* pNode = pSources->GetFirst();
            InventoryTileSource* pSource = (InventoryTileSource*)pNode->m_pData;
            int iLeft = pTile->m_iCount;
            if (pTile->m_iTileType == TILE_TYPE_INVENTORY) {
                while (pNode && iLeft > 0) {
                    int iTaken = 0;
                    Inventory* pInventory = pSource->m_pOwnerInventory;
                    if (pInventory) {
                        ItemStack* pStack = pInventory->FindItemStack(pTile->GetItem());
                        if (pStack) {
                            iTaken = abs(pStack->m_iCount);
                            ClearOwner(pTile->GetItemData());
                            if (abs(pStack->m_iCount) >= iLeft) iTaken = iLeft;
                            if (pTile->GetItemData()) {
                                ItemData* pItemData = pTile->GetItemData();
                                GetActorOf(PLAYER)->m_kInventory.AddItem(PLAYER, pTile->GetItem(), 1, false, &pItemData);
                                if (pStack->m_iCount > 0) {
                                    pInventory->RemoveItemCount(UI_GetServiceActor(), pTile->GetItem(), pTile->GetItemData(), 1, false);
                                } else {
                                    // The merchant restocks the item, so the player's gets data of its own.
                                    ItemStack* pBought = GetActorOf(PLAYER)->m_kInventory.FindItemStack(pTile->GetItem());
                                    if (pBought) {
                                        PLAYER;
                                        RemoveItemDataFromStack(pBought, pItemData, false);
                                        ItemData* pNew = CreateItemData(pTile->GetItem());
                                        pNew->m_pScript = pItemData->m_pScript;
                                        pNew->m_pVariables = pItemData->m_pVariables;
                                        pItemData->m_pVariables = 0;
                                        pTile->SetItemData(pNew);
                                        pBought->m_pVariables->AddFirstEmpty(pNew);
                                    }
                                }
                            } else {
                                GetActorOf(PLAYER)->m_kInventory.AddItem(PLAYER, pTile->GetItem(), iTaken, false, 0);
                                if (pStack->m_iCount > 0) pInventory->RemoveItemCount(UI_GetServiceActor(), pTile->GetItem(), 0, iTaken, false);
                            }
                        }
                        iLeft -= iTaken;
                    } else if (pSource->m_pReference) {
                        Reference* pReference = pSource->m_pReference;
                        iTaken = pSource->m_iTotal;
                        if (pSource->m_iTotal <= iLeft) {
                            ClearOwner(pReference->GetAttachedItemData());
                            if (GetObjectType(pTile->m_pItem) != OBJECT_TYPE_WEAPON && GetObjectType(pTile->m_pItem) != OBJECT_TYPE_ARMOR
                                && pReference->GetAttachedItemData() && !pReference->GetAttachedItemData()->m_pScript
                                && !pReference->GetAttachedItemData()->m_iCondition && pReference->GetAttachedItemData()->m_fTimeLeft == 0.0f
                                && !pTile->m_pItem->GetEnchantment() && pReference->GetAttachedItemData()->m_fCharge == -1.0f) {
                                delete pReference->GetAttachedItemData();
                                pReference->ClearAttachedItemData();
                            }
                            GetActorOf(PLAYER)->m_kInventory.AddItemByReference(PLAYER, pReference, &iTaken);
                            pReference->ClearAttachedItemData();
                            if (pTile->m_pItem->GetSourceMod() && pTile->m_pItem->GetSourceMod()->GetFlag01()) pReference->Delete();
                            else delete pReference;
                        } else {
                            pReference->GetAttachedItemData()->m_iCount = pReference->GetAttachedItemData()->m_iCount - iLeft;
                            GetActorOf(PLAYER)->m_kInventory.AddItemCount(PLAYER, pTile->GetItem(), iLeft, 0);
                        }
                        iLeft -= iTaken;
                    }
                    pNode = pSources->GetNext();
                    if (pNode) pSource = (InventoryTileSource*)pNode->m_pData;
                }
            } else {
                PropertyKey kContainer;
                kContainer.m_id = g_idMenuBarter_Container;
                Inventory* pContainer = (Inventory*)pMenu->GetProperty(kContainer, 8, 0, 0).m_pPointer;
                pContainer->AddItem(UI_GetServiceActor(), pTile->m_pItem, pTile->m_iCount, false, &pTile->m_pItemData);
                GetActorOf(PLAYER)->m_kInventory.RemoveItemCount(PLAYER, pTile->GetItem(), pTile->GetItemData(), pTile->GetCount(), false);
            }
        }
        g_pWorldController->m_pInventoryData->DeleteAllTiles();
        g_pWorldController->m_pInventoryData->AddInventoryItems(&GetActorOf(PLAYER)->m_kInventory, TILE_TYPE_INVENTORY);
        UI_UpdateInventoryTiles();
        UI_UpdateContainerContents(1);
        UI_UpdateWeightBar();
        UI_UpdateInventoryWindowTitle();
    }
    return true;
}
