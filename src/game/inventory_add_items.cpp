// Populates inventory and contents tiles from the underlying item stacks.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/inventory_data.h>
#include <game/light.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/skill.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuContents_PickPocket;
extern UI_ID g_idMenuContents_Actor;
extern UI_ID g_idMenuContents_ObjectContainer;

int InventoryData::AddInventoryItems(Inventory* pInventory, int iTileType) {   // 0x00633510
    int iPickpocket = 0;
    float fSneak = 0.0f;
    Element* pContents = UI_FindMenu(g_idMenuContents);
    if (pContents) {
        PropertyKey kPickpocket;
        kPickpocket.m_id = g_idMenuContents_PickPocket;
        iPickpocket = pContents->GetProperty(*(const int*)&kPickpocket, 1, 0, 0).m_iInteger;
        if (iPickpocket && g_pWorldController->GetMobilePlayer()->GetMovementBit(MOVEMENT_BIT_SNEAKING)
            && iTileType != TILE_TYPE_INVENTORY) {
            Element* pMenu = UI_FindMenu(g_idMenuContents);
            pMenu->GetProperty((Property)g_idMenuContents_Actor, 8, 0, 0);
            fSneak = g_pWorldController->GetMobilePlayer()->GetSkillValue(SKILL_SNEAK);
        }
    }

    int iAdded = 0;
    for (IteratedList::Node* pNode = pInventory->m_kItemStacks.GetFirst(); pNode; pNode = pNode->m_pNext) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        bool bCanCarry = true;
        if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_LIGHT
            && !(((Light*)pStack->m_pObject)->m_uiFlags & 2)) bCanCarry = false;
        if (strcmp(pStack->m_pObject->GetObjectID(), "WerewolfRobe") == 0 || !bCanCarry) continue;

        bool bTraded = IsTradedKind(iTileType, pStack->m_pObject->m_kObjectType.Get());
        if (iPickpocket && g_pWorldController->GetMobilePlayer()->GetMovementBit(MOVEMENT_BIT_SNEAKING)
            && iTileType != TILE_TYPE_INVENTORY) {
            PropertyKey kObject;
            kObject.m_id = g_idMenuContents_ObjectContainer;
            Actor* pActor = (Actor*)pContents->GetProperty(kObject, 8, 0, 0).m_pPointer;
            if (!pActor->GetEquippedItem(pStack->m_pObject) && (float)(TES3_Rand(0) % 100) <= fSneak) {
                iAdded += AddStackTile(pStack, iTileType, pInventory, abs(pStack->m_iCount), bTraded, 0) != 0;
            }
        } else {
            if (iTileType == TILE_TYPE_INVENTORY && pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON
                && !g_kPlayerWeapons.Contains(pStack)) {
                g_kPlayerWeapons.AddTail(pStack);
            }
            // The normal path reports whether the latest eligible stack produced a tile.
            iAdded = AddStackTile(pStack, iTileType, pInventory, abs(pStack->m_iCount), bTraded, 0) != 0;
        }
    }
    return iAdded;
}
