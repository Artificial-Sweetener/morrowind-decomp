// Picking up the item of an inventory tile with the cursor. Function names are
// working names.
#include <game/actor.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/weapon.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

extern "C" __declspec(dllimport) int sprintf(char* pcBuffer, const char* pcFormat, ...);
extern UI_ID g_idMenuInventory_count;            // 0x007d3966

void UI_ShowCountMenu(const char* pcName, float fCount, InventoryTile* pTile, Element* pElement, int iA, int iB);   // 0x00603170
void UI_AttachTileToCursor(InventoryTile* pTile, int iTileType);   // 0x005d14f0 (MWSE)
void UI_RequestClearHelpMenu();                  // 0x00595e20
void UI_UpdateArmorRating();                     // 0x005cdc30
void UpdateInventoryCharacterImage(int iForce);  // 0x005cd2a0
void UI_SetMultiFillBar(int iCurrent, int iMax, float fRed, float fGreen, float fBlue);   // 0x005f5410
void UI_UnequipInventoryTile(InventoryTile* pTile, int iCount, Element* pElement);   // 0x005d0870

#define PLAYER g_pWorldController->GetMobilePlayer()

// Splits iCount items off a tile and puts them on the cursor.
static inline InventoryTile* PickUp(InventoryTile** ppTile, int iCount, int iTileType) {
    InventoryTile* pPicked = g_pWorldController->m_pInventoryData->SplitTile(ppTile, iCount);
    UI_AttachTileToCursor(pPicked, iTileType);
    return pPicked;
}

// Picks up iCount items of a tile. Without a count it asks for one if the tile
// holds several. An equipped item is taken off first. Returns what is left of
// the tile, or null if the count menu or the other function takes over.
InventoryTile* UI_SelectInventoryTile(InventoryTile* pTile, int iCount, Element* pElement) {   // 0x005cbae0
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (!pMenu) return 0;
    if (!pTile) return 0;
    InventoryTile* pRest = pTile;
    g_bMenuInventoryUpdateRequested = true;
    if (!iCount) {
        if (pTile->m_iCount > 1) {
            UI_ShowCountMenu(pTile->m_pItem->GetName(), (float)pTile->GetCount(), pTile, pElement, 1, 0);
            return 0;
        }
        iCount = 1;
    }
    if (pTile->m_uiFlags & TILE_FLAGS_EQUIPPED) {
        UI_UnequipInventoryTile(pTile, iCount, pElement);
        return 0;
    }
    bool bBusy = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    InventoryTile* pPicked;
    if (pTile->m_uiFlags != TILE_FLAGS_BARTERED) {
        pTile->m_uiFlags = 1;
        pPicked = PickUp(&pRest, iCount, TILE_TYPE_INVENTORY);
    } else {
        pPicked = PickUp(&pRest, iCount, TILE_TYPE_BARTER);
    }
    UI_RequestClearHelpMenu();
    if (pRest != pPicked && pRest) {
        if (pRest->m_pElement) {
            Element* pCount = pRest->m_pElement->FindChild(g_idMenuInventory_count);
            if (pRest->m_iCount > 1) {
                if (pCount) {
                    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
                    if (pRest->m_iCount > 9999) sprintf(pcBuffer, "%d%s", pRest->m_iCount / 1000, "K");
                    else sprintf(pcBuffer, "%d", pRest->m_iCount);
                    pCount->SetText(pcBuffer);
                }
            } else {
                if (pCount) delete pCount;
            }
        }
    } else {
        UI_UpdateInventoryTiles();
    }
    if (!bBusy) pMenu->PerformLayout(1);
    return pRest;
}

static inline Actor* GetActor(MobilePlayer* pPlayer) { Actor* pActor = pPlayer->m_pNPCInstance; return pActor; }
static inline int GetAmmoCount(MobilePlayer* pPlayer) { return (unsigned short)pPlayer->m_sReadiedAmmoCount; }
static inline void SetAmmoCount(MobilePlayer* pPlayer, int iCount) { pPlayer->m_sReadiedAmmoCount = iCount; }
static inline int GetObjectType(BaseObject* pObject) { return pObject->m_kObjectType.Get(); }
static inline Reference* GetReference(MobileActor* pMobile) { Reference* pReference = pMobile->m_pReference; return pReference; }
static inline Reference* GetFirstPersonReference(MobilePlayer* pPlayer) { Reference* pReference = pPlayer->m_pFirstPersonReference; return pReference; }
// Actor flag 0x80000000 (no MWSE name): the body parts need to be updated.
static inline bool GetBodyPartsChanged(MobilePlayer* pPlayer) { return (pPlayer->m_uiActorFlags >> 31) & 1; }
static inline void ClearBodyPartsChanged(MobilePlayer* pPlayer) { pPlayer->m_uiActorFlags &= 0x7FFFFFFF; }
static inline bool HasRangedWeapon() {
    return PLAYER->m_pReadiedWeapon && ((Weapon*)PLAYER->m_pReadiedWeapon->m_pObject)->m_cWeaponType >= 11;
}
#define UNEQUIP() GetActor(PLAYER)->UnequipItem(pTile->GetItem(), true, PLAYER, false, pTile->GetItemData())

// Takes the item of an equipped tile off the player, then picks up iCount of
// it. What is left of a stack stays equipped. For a weapon that shoots, the
// readied ammunition's count goes down as well.
void UI_UnequipInventoryTile(InventoryTile* pTile, int iCount, Element* pElement) {   // 0x005d0870
    InventoryTile* pRest = 0;
    if (!pElement) pElement = pTile->m_pElement;
    g_bMenuInventoryUpdateRequested = true;
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (pMenu && (pRest = pTile) != 0) {
        if (pTile->m_pItemData && pTile->m_pItemData->m_pScript) {
            int iIndex;
            if (((Script*)pTile->m_pItemData->m_pScript)->GetLocalVarIndexAndType("OnPCEquip", &iIndex) == 's') pTile->m_pItemData->m_pVariables->m_psShortValues[iIndex] = 0;
        }
        if (&PLAYER->m_kCurrentEnchantedItem && PLAYER->m_kCurrentEnchantedItem.m_pObject == pTile->m_pItem) {
            UI_DeselectMagic();
            PLAYER->SetCurrentMagicFromEquipmentStack(0);
        }
        if (GetActor(PLAYER)->GetEquippedItemExact(pTile->GetItem(), pTile->GetItemData())) {
            if (GetObjectType(pTile->m_pItem) == 'PAEW' && ((Weapon*)pTile->m_pItem)->m_cWeaponType < 12) {
                pMenu->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sSkillHandtohand));
            }
            BaseObject* pItem = pTile->m_pItem;
            switch (GetObjectType(pItem)) {
            case 'OMMA':   // AMMO
                if (HasRangedWeapon()) {
                    if (pTile->m_iCount - iCount < 1) UNEQUIP();
                    break;
                }
                if (GetAmmoCount(PLAYER) - iCount > 0) {
                    SetAmmoCount(PLAYER, GetAmmoCount(PLAYER) - iCount);
                    break;
                }
                UNEQUIP();
                PLAYER->m_sReadiedAmmoCount = 0;
                PLAYER->m_pReadiedAmmo = 0;
                break;
            case 'PAEW':   // WEAP
            case 'BORP':   // PROB
            case 'KCOL':   // LOCK
                if (HasRangedWeapon()) {
                    if (GetAmmoCount(PLAYER) - iCount > 0) {
                        SetAmmoCount(PLAYER, GetAmmoCount(PLAYER) - iCount);
                        break;
                    }
                    PLAYER->m_pReadiedAmmo = 0;
                    PLAYER->m_sReadiedAmmoCount = 0;
                }
                UNEQUIP();
                PLAYER->UnreadyWeapon();
                PLAYER->SetReadiedWeapon(0);
                if (UI_FindMenu(g_idMenuMulti)) {
                    UI_SetCurrentMagicIcon(0);
                    UI_SetMultiFillBar(1, 1, 1.0f, 0.5f, 0.5f);
                }
                break;
            case 'HGIL':   // LIGH
                GetActor(PLAYER)->UnequipItem(pItem, true, PLAYER, false, pTile->GetItemData());
                break;
            case 'OMRA':   // ARMO: only a shield is like a light
                if (((Armor*)pTile->m_pItem)->m_iSlot == 8) {
                    GetActor(PLAYER)->UnequipItem(pItem, true, PLAYER, false, pTile->GetItemData());
                    break;
                }
                // falls through
            default:
                UNEQUIP();
                break;
            }
            if (GetBodyPartsChanged(PLAYER)) {
                GetReference(PLAYER)->UpdateBipedParts();
                GetReference(PLAYER)->GetSceneNode()->Update(0.0f, false, true);
                GetFirstPersonReference(PLAYER)->UpdateBipedParts();
                GetFirstPersonReference(PLAYER)->GetSceneNode()->Update(0.0f, false, true);
                ClearBodyPartsChanged(PLAYER);
            } else {
                GetReference(PLAYER)->GetAttachedAnimationData()->UpdateTextKeys(0);
                GetFirstPersonReference(PLAYER)->GetAttachedAnimationData()->UpdateTextKeys(0);
            }
            if (pTile->m_iCount > 1) pTile = g_pWorldController->m_pInventoryData->SplitTile(&pRest, iCount);
            if (pRest != pTile && pRest) {
                Element* pInventory = UI_FindMenu(g_idMenuInventory);
                bool bBusy = pInventory->m_iUpdateReqTimestamp != 0;
                Element* pCount = pElement->FindChild(g_idMenuInventory_count);
                if (pRest && pRest->m_iCount > 1) {
                    UI_FindMenu(g_idMenuInventory)->TimingUpdate();
                    if (pRest && pRest->m_iCount > 1) {
                        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
                        if (pRest->m_iCount > 9999) sprintf(pcBuffer, "%d%s", pRest->m_iCount / 1000, "K");
                        else sprintf(pcBuffer, "%d", pRest->m_iCount);
                        pCount->SetText(pcBuffer);
                    }
                    pRest->m_uiFlags = TILE_FLAGS_EQUIPPED;
                }
                if (!bBusy) pInventory->PerformLayout(1);
            }
            bool bUpdated = false;
            pTile->m_uiFlags = 1;
            if (pElement && pTile->m_pElement && (!pRest || pRest == pTile) && UI_FindMenu(g_idMenuBarter)) {
                delete pTile->m_pElement;
                g_bMenuInventoryUpdateRequested = true;
                MenuInventory_OnUpdate(UI_FindMenu(g_idMenuInventory), UI_EVENT_UPDATE, 0, 0, UI_FindMenu(g_idMenuInventory));
                UI_UpdateEncumbrance();
                const char* pcTitle;
                MobilePlayer* pPlayer = PLAYER;
                if (pPlayer->m_pReadiedWeapon) pcTitle = pPlayer->m_pReadiedWeapon->m_pObject->GetName();
                else pcTitle = (const char*)g_pWorldController->GetGameSettingValue(GMST_sSkillHandtohand);
                Element* pInventory = UI_FindMenu(g_idMenuInventory);
                if (pInventory) {
                    pInventory->TimingUpdate();
                    pInventory->SetText(pcTitle);
                    pInventory->PerformLayout(1);
                }
                bUpdated = true;
            }
            UI_AttachTileToCursor(pTile, TILE_TYPE_INVENTORY);
            if (!bUpdated) UI_UpdateInventoryTiles();
            UI_UpdateArmorRating();
            g_pWorldController->m_pInventoryData->SortTiles(TILE_TYPE_INVENTORY);
            UpdateInventoryCharacterImage(0);
        }
    }
    if (pTile->m_pItem->GetEnchantment()) UI_UpdateContainerContents(0);
}
