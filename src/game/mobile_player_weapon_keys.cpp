// TES3::MobilePlayer: the "next weapon" and "previous weapon" keys. They step
// through the player's weapons as if clicking on them in the inventory menu.
#include <game/actor.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/world_controller.h>

void UI_SelectInventoryTile(InventoryTile* pTile, int iA, Element* pElement);   // 0x005cbae0
// Working name. The click on the character's picture: equips the tile on the cursor.
bool UI_OnCharacterImageClick(Element* pElement, int iA, int iB, int iC, Element* pSource);   // 0x005cb740

typedef IteratedList::Node Node;

// The entry of a stack that is in the best condition, if each item has one.
static inline ItemData* GetBestItemData(ItemStack* pStack) {
    ItemData* pBest = 0;
    unsigned int i = 0;
    if (pStack->m_pVariables && (unsigned int)pStack->m_iCount <= pStack->m_pVariables->m_uiSize) {
        int iBest = 0;
        for (; pStack->m_pVariables && i < pStack->m_pVariables->m_uiSize; i++) {
            ItemData* pItemData = pStack->m_pVariables->m_pData[i];
            if (pItemData && pItemData->m_iCondition > iBest) {
                pBest = pItemData;
                iBest = pItemData->m_iCondition;
            }
        }
    }
    return pBest;
}

static inline void EquipTile(InventoryTile* pTile) {
    UI_SelectInventoryTile(pTile, pTile->m_iCount, pTile->m_pElement);
    UI_OnCharacterImageClick(pTile->m_pElement, 0, 0, 0, pTile->m_pElement);
}

// Takes the next weapon that isn't worn out, going round the list once.
void MobilePlayer::ReadyNextWeapon() {   // 0x0056c090
    Node* pFirst = g_kPlayerWeapons.GetFirst();
    Node* pNode = pFirst;
    if (!pFirst) return;
    if (m_pReadiedWeapon) {
        BaseObject* pReadied = m_pReadiedWeapon->m_pObject;
        InventoryTile* pReadiedTile = g_pWorldController->m_pInventoryData->FindTile(pReadied);
        bool bWrapped = false;
        if (pReadiedTile) {
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            ItemStack*& rpStack = pStack;   // the reference decides the registers
            while (pReadiedTile->m_pItem != rpStack->m_pObject && !bWrapped) {
                pNode = pNode->m_pNext;
                if (!pNode) {
                    bWrapped = true;
                    pNode = pFirst;
                }
                pStack = (ItemStack*)pNode->m_pData;
            }
        }
        bool bAgain = false;
        pNode = pNode->m_pNext;
        while (true) {
            if (bAgain) return;
            if (!pNode) {
                bAgain = true;
                pNode = pFirst;
            }
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                ItemData* pBest = GetBestItemData(pStack);
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(
                    pStack->m_pObject, pBest, TILE_TYPE_INVENTORY);
                if (!pTile->m_pItemData || pTile->m_pItemData->m_iCondition > 1) {
                    if (pTile != pReadiedTile) EquipTile(pTile);
                    return;
                }
                pNode = pNode->m_pNext;
            } else {
                pNode = pNode->m_pNext;
            }
        }
    } else {
        while (true) {
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                ItemData* pBest = GetBestItemData(pStack);
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(
                    pStack->m_pObject, pBest, TILE_TYPE_INVENTORY);
                if (!pTile) return;
                if (!pTile->m_pItemData || pTile->m_pItemData->m_iCondition > 1) {
                    EquipTile(pTile);
                    return;
                }
                pNode = pNode->m_pNext;
            } else {
                pNode = pNode->m_pNext;
            }
        }
    }
}

// The same backwards. With no readied weapon it doesn't step past a worn-out weapon,
// so the original never returns when the first one it finds is worn out.
void MobilePlayer::ReadyPreviousWeapon() {   // 0x0056c2a0
    Node* pFirst = g_kPlayerWeapons.GetFirst();
    Node* pNode = pFirst;
    if (!pFirst) return;
    Node* pLast = pFirst;
    for (Node* p = g_kPlayerWeapons.GetNext(); p; p = p->m_pNext) pLast = p;
    if (m_pReadiedWeapon) {
        BaseObject* pReadied = m_pReadiedWeapon->m_pObject;
        InventoryTile* pReadiedTile = g_pWorldController->m_pInventoryData->FindTile(pReadied);
        bool bWrapped = false;
        if (pReadiedTile) {
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            ItemStack*& rpStack = pStack;   // the reference decides the registers
            while (pReadiedTile->m_pItem != rpStack->m_pObject && !bWrapped) {
                pNode = pNode->m_pNext;
                if (!pNode) {
                    bWrapped = true;
                    pNode = pFirst;
                }
                pStack = (ItemStack*)pNode->m_pData;
            }
        }
        bool bAgain = false;
        pNode = pNode->m_pPrev;
        while (true) {
            if (bAgain) return;
            if (!pNode) {
                bAgain = true;
                pNode = pLast;
            }
            ItemStack* pStack = (ItemStack*)pNode->m_pData;
            if (pStack->m_pObject == pReadied) {
                pNode = pNode->m_pPrev;
                continue;
            }
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                ItemData* pBest = GetBestItemData(pStack);
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(
                    pStack->m_pObject, pBest, TILE_TYPE_INVENTORY);
                if (!pTile->m_pItemData || pTile->m_pItemData->m_iCondition > 1) {
                    if (pTile != pReadiedTile) EquipTile(pTile);
                    return;
                }
                pNode = pNode->m_pPrev;
            } else {
                pNode = pNode->m_pPrev;
            }
        }
    } else {
        while (true) {
            ItemStack* pStack = (ItemStack*)pLast->m_pData;
            if (m_pReadiedWeapon && pStack->m_pObject == m_pReadiedWeapon->m_pObject) {
                pLast = pLast->m_pPrev;
            }
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                ItemData* pBest = GetBestItemData(pStack);
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileForItem(
                    pStack->m_pObject, pBest, TILE_TYPE_INVENTORY);
                if (!pTile->m_pItemData || pTile->m_pItemData->m_iCondition > 1) {
                    EquipTile(pTile);
                    return;
                }
            } else {
                pLast = pLast->m_pPrev;
            }
        }
    }
}
