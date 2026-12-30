// Adding items by count, without passing in item data (MWSE AddItemWithoutData).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/debug.h>
#include <game/inventory_gold.h>
#include <game/item_data.h>
#include <game/light.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

enum ItemDataKind {
    DATA_NONE,
    DATA_REFERENCE,
    DATA_DURABILITY,
    DATA_USES,
    DATA_LIGHT_TIME,
    DATA_CHARGE
};

// The optional data allocation still takes an exception state when the caller passes null.
static inline void SetStackData(ItemStack* pStack, ItemData* pData) {
    pStack->m_pVariables = 0;
    if (pData) {
        pStack->m_pVariables = new ItemDataArray;
        pStack->m_pVariables->SetAtGrow(0, pData);
    }
}

// Each scripted item gets its own variables. Set OnPCAdd only for the player.
static inline void InitializeScripts(Inventory* pInventory, ItemStack* pStack, BaseObject* pObject, int iCount) {
    if (pObject->GetScript()) {
        Script* pScript = pObject->GetScript();
        if (iCount > 0) {
            if (!pStack->m_pVariables) pStack->m_pVariables = new ItemDataArray;
            unsigned int uiCount = abs(pStack->m_iCount);
            for (unsigned int i = 0; i < uiCount; ++i) {
                ItemData* pData = 0;
                if (i < pStack->m_pVariables->m_uiSize) pData = pStack->m_pVariables->m_pData[i];
                if (!pData) {
                    pData = CreateItemData(pObject);
                    pStack->m_pVariables->AddFirstEmpty(pData);
                }
                if (!pData->m_pScript) {
                    pData->m_pScript = pScript;
                    if (pData->m_pScript) pData->m_pVariables = ((Script*)pData->m_pScript)->CopyVariables();
                    Actor* pActor = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
                    // Keep the actor in a local through the inventory comparison.
                    Actor*& rpActor = pActor;
                    if (pInventory == &rpActor->m_kInventory) {
                        int iVariable;
                        if (((Script*)pData->m_pScript)->GetLocalVarIndexAndType("OnPCAdd", &iVariable) == 's')
                            pData->m_pVariables->m_psShortValues[iVariable] = 1;
                    }
                }
            }
        }
    }
}

int Inventory::AddItemCount(MobileActor* pMobile, BaseObject* pObject, int iCount, int iReplace) {
    if (pMobile) {
        Statistic* pEncumbrance = &pMobile->m_kEncumbrance;
        pEncumbrance->ModCurrentWithCaps(pObject->GetWeight() * iCount, false, false, false);
        if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
    }
    switch (pObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_REFERENCE:
        ReportWarning("Never call the third addobject with a reference. This item will not be added!");
        // Fall through to the rejection shared by non-items.
    case OBJECT_TYPE_CREATURE:
    case OBJECT_TYPE_LEVELED_CREATURE:
    case OBJECT_TYPE_ACTIVATOR:
    case OBJECT_TYPE_SPELL:
    case OBJECT_TYPE_ENCHANTMENT:
    case OBJECT_TYPE_CONTAINER:
    case OBJECT_TYPE_DOOR:
    case OBJECT_TYPE_STATIC:
    case OBJECT_TYPE_BODY_PART:
    case OBJECT_TYPE_NPC:
        return 0;
    }

    // The larger gold piles use the single coin object with the supplied count.
    BaseObject* pItem = pObject;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    sprintf(pcBuffer, "%s", pObject->GetObjectID());
    if (!_strnicmp(pcBuffer, "Gold_", 5)) {
        BaseObject* pGold = g_pGoldItem;
        for (int i = 1; i < 5; ++i) {
            if (!_stricmp(pcBuffer, g_akGoldPiles[i].m_pcID)) {
                pItem = pGold;
                goto addItem;
            }
        }
        if (pObject != pGold)
            ReportWarning("Did you add a new type of gold?\r\nIt needs to be added to the TES3Container.cpp file.\r\n");
    }
addItem:
    if (!iCount) {
        ReportWarning("Count of 0 not allowed on items. Fix the count on \"%s\".", pItem->GetObjectID());
        iCount = 1;
    }

    m_ucFlags |= 1;
    int iKind = DATA_NONE;
    switch (pItem->m_kObjectType.Get()) {
    case OBJECT_TYPE_LIGHT:
        if (((Light*)pItem)->m_iTime != -1) iKind = DATA_LIGHT_TIME;
        break;
    case OBJECT_TYPE_REPAIR_TOOL:
    case OBJECT_TYPE_PROBE:
    case OBJECT_TYPE_LOCKPICK:
        iKind = DATA_USES;
        break;
    case OBJECT_TYPE_BOOK:
    case OBJECT_TYPE_CLOTHING:
        if (pItem->GetEnchantment()) iKind = DATA_CHARGE;
        break;
    case OBJECT_TYPE_WEAPON:
        if (((Object*)pItem)->IsProjectile()) break;
        // Non-projectile weapons and armor have durability.
    case OBJECT_TYPE_ARMOR:
        iKind = DATA_DURABILITY;
        break;
    }

    ItemStack* pStack;
    IteratedList::Node* pNode = m_kItemStacks.GetFirst();
    if (!pNode) goto newStack;
    for (; pNode; pNode = m_kItemStacks.GetNext()) {
        pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pItem) break;
    }
    if (pStack && pStack->m_pObject == pItem) {
        // Only the low byte selects replacement of the old count and data.
        if ((unsigned char)iReplace) {
            pStack->m_iCount = iCount;
            ItemDataArray* pArray = pStack->m_pVariables;
            if (pArray) {
                for (unsigned int i = 0; i < pArray->m_uiSize; ++i) pArray->m_pData[i] = 0;
                pArray->m_uiSize = 0;
                pArray->m_uiFilled = 0;
            }
        } else {
            // Restocking stacks keep their counts negative.
            if (iCount < 0) {
                if (pStack->m_iCount > 0) pStack->m_iCount = -pStack->m_iCount;
                iCount = -iCount;
            }
            if (pStack->m_iCount >= 0) pStack->m_iCount += iCount;
            else pStack->m_iCount -= iCount;
        }
        InitializeScripts(this, pStack, pObject, iCount);
    } else {
    newStack:
        char* pcName = g_kThreadSafeStringBuffer.Get();
        sprintf(pcName, "containerObj %s", pItem->GetObjectID());
        g_pcAnimGroupListName = pcName;
        pStack = new ItemStack;
        pStack->m_iCount = iCount;
        pStack->m_pObject = pItem;
        SetStackData(pStack, 0);
        if (pMobile == g_pWorldController->GetMobilePlayer() && pItem->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
            if (!g_kPlayerWeapons.Contains(pStack)) g_kPlayerWeapons.AddTail(pStack);
        }
        InitializeScripts(this, pStack, pObject, iCount);

        // This overload never selects the reference case. The shared code for
        // that case still uses a null reference in the original.
        if (iKind) {
            switch (iKind) {
            case DATA_REFERENCE: {
                pStack->m_pVariables = new ItemDataArray;
                Reference* pReference = 0;
                ItemData* pData = pReference->GetAttachedItemData();
                pStack->m_pVariables->AddFirstEmpty(pData);
                pReference->ClearAttachedItemData();
                break;
            }
            }
        }
        m_kItemStacks.AddTail(pStack);
    }
    Sort();
    // The boolean casts give VC6 the same shifts as GetFlagBit, leaving room
    // to inline both calls to SetAtGrow in InitializeScripts.
    unsigned int uiFlags = (signed char)m_ucFlags;
    if (!bool((uiFlags >> 1) & 1) || !bool((uiFlags >> 2) & 1)) UpdateContentFlags();
    if (pStack->m_pObject->GetEnchantment() && g_pWorldController
        && g_pWorldController->GetMobilePlayer() && g_pWorldController->GetMobilePlayer()->m_pNPCInstance
        && this == &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kInventory) {
        UI_UpdateContainerContents(1);
    }
    if (pMobile) UpdateInternalLight(pMobile);
    return pStack->m_iCount;
}
