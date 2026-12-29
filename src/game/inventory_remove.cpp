// Taking items out of an inventory.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <game/actor.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/inventory_gold.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/vector3.h>
#include <game/world_controller.h>


// The alchemy menu must not keep apparatus that is gone.
static inline void ForgetApparatus(BaseObject* pObject) {
    if (pObject->m_kObjectType.Get() == 'APPA') {
        for (int i = 0; i < 4; i++) {
            if (g_pWorldController->GetMobilePlayer()->m_apLastUsedApparatus[i] == pObject) {
                g_pWorldController->GetMobilePlayer()->m_apLastUsedApparatus[i] = 0;
            }
        }
    }
}

void Inventory::RemoveItemData(MobileActor* pMobile, BaseObject* pObject, ItemData* pItemData) {
    ForgetApparatus(pObject);
    Statistic* pEncumbrance = pMobile ? &pMobile->m_kEncumbrance : 0;
    if (pMobile) {
        if (pItemData) {
            pEncumbrance->ModCurrentWithCaps(pObject->GetWeight() * (unsigned int)pItemData->m_iCount * -1.0f, false, false, false);
            if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
        } else {
            pEncumbrance->ModCurrentWithCaps(pObject->GetWeight() * -1.0f, false, false, false);
            if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
        }
    }
    for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode; pNode = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pObject) {
            int iRemaining = abs(pStack->m_iCount) - 1;
            if (!iRemaining) {
                m_kItemStacks.RemoveData(pStack);
                if (pItemData) delete pItemData;
                if (pStack->m_pVariables) delete pStack->m_pVariables;
                delete pStack;
            } else {
                ItemDataArray* pArray = pStack->m_pVariables;
                if (pArray) {
                    for (int i = 0; i < (int)pArray->m_uiSize; i++) {
                        if (pArray->m_pData[i] == pItemData) {
                            pStack->m_pVariables->RemoveAndFill(i);
                            if (pItemData) delete pItemData;
                            break;
                        }
                    }
                }
                // A negative count marks a restocking stack. Separate stores keep
                // the remaining count in ebp across the instance search.
                if (pStack->m_iCount < 0) pStack->m_iCount = -iRemaining;
                else pStack->m_iCount = iRemaining;
            }
            break;
        }
    }
    if (GetFlagBit(1) || GetFlagBit(2)) UpdateContentFlags();
    if (pMobile) UpdateInternalLight(pMobile);
}

ItemData* Inventory::RemoveItem(MobileActor* pMobile, BaseObject* pObject, unsigned int uiIndex) {
    ItemData* pResult = 0;
    ForgetApparatus(pObject);
    // Forming the pointer before the check keeps pMobile in ebp and the result on the stack.
    Statistic* pEncumbrance = pMobile ? &pMobile->m_kEncumbrance : 0;
    if (pMobile) {
        pEncumbrance->ModCurrentWithCaps(pObject->GetWeight() * -1.0f, false, false, false);
        if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
    }
    for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode; pNode = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pObject) {
            if (abs(pStack->m_iCount) <= 1) {
                m_kItemStacks.RemoveData(pStack);
                if (pMobile == g_pWorldController->GetMobilePlayer()) g_kPlayerWeapons.RemoveData(pStack);
                if (pStack->m_pVariables) {
                    pResult = pStack->m_pVariables->TakeAndFill(uiIndex);
                    if (pStack->m_pVariables) delete pStack->m_pVariables;
                }
                delete pStack;
            } else {
                int iRemaining = abs(pStack->m_iCount) - 1;
                if (pStack->m_iCount < 0) iRemaining = -iRemaining;
                pStack->m_iCount = iRemaining;
                if (pStack->m_pVariables) pResult = pStack->m_pVariables->TakeAndFill(uiIndex);
            }
            break;
        }
    }
    if (GetFlagBit(1) || GetFlagBit(2)) UpdateContentFlags();
    if (pMobile) UpdateInternalLight(pMobile);
    return pResult;
}

int Inventory::RemoveItemCount(MobileActor* pMobile, BaseObject* pObject, ItemData* pItemData, int iCount,
                               bool bDeleteItemData) {
    int iHeld = 0;
    bool bFound = false;
    if (pMobile) {
        pMobile->m_kEncumbrance.ModCurrentWithCaps(pObject->GetWeight() * iCount * -1.0f, false, false, false);
        if (pMobile == g_pWorldController->GetMobilePlayer()) UI_UpdateEncumbrance();
    }
    for (IteratedList::Node* pNode = m_kItemStacks.GetFirst(); pNode; pNode = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        if (pStack->m_pObject == pObject) {
            if (pStack->m_pVariables) {
                for (unsigned int i = 0; i < pStack->m_pVariables->m_uiSize && !bFound; i++) {
                    ItemData* pEntry = pStack->m_pVariables->m_pData[i];
                    if (iCount <= 1 && pEntry == pItemData) {
                        pStack->m_pVariables->RemoveAndFill(i);
                        bFound = true;
                    }
                    if (pEntry) iHeld++;
                }
                if (pStack->m_pVariables->m_uiSize < 1) {
                    if (pStack->m_pVariables) delete pStack->m_pVariables;
                    pStack->m_pVariables = 0;
                }
            }
            if (iCount < 1) iCount = 1;
            if (bFound) {
                if (pStack->m_iCount < 0) pStack->m_iCount++;
                else pStack->m_iCount--;
            } else {
                if (pStack->m_iCount < 0) pStack->m_iCount += iCount;
                else pStack->m_iCount -= iCount;
            }
            if (!pStack->m_iCount) {
                m_kItemStacks.RemoveData(pStack);
                if (pObject && pObject->GetEnchantment() && g_pWorldController
                    && g_pWorldController->GetMobilePlayer() && g_pWorldController->GetMobilePlayer()->m_pNPCInstance
                    && this == &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kInventory) {
                    UI_UpdateContainerContents(0);
                }
                if (pMobile == g_pWorldController->GetMobilePlayer()) g_kPlayerWeapons.RemoveData(pStack);
                if (bDeleteItemData && pStack->m_pVariables) {
                    delete pStack->m_pVariables;
                    pStack->m_pVariables = 0;
                }
                delete pStack;
            }
        }
    }
    if (GetFlagBit(1) || GetFlagBit(2)) UpdateContentFlags();
    if (pMobile) UpdateInternalLight(pMobile);
    return iCount;
}

// The exterior lookup takes a point copied by the out-of-line constructor.
class ExteriorCellSource {
public:
    Cell* GetOrCreateExteriorCell(PointArgument kPosition, bool* pbCreated);
};

void Inventory::DropItem(MobileActor* pMobile, BaseObject* pObject, ItemData* pItemData, int iCount,
                         PointArgument kPosition, PointArgument kOrientation, bool bIgnoreItemData) {
    if (pMobile && pObject == pMobile->m_kCurrentEnchantedItem.m_pObject
        && pItemData == pMobile->m_kCurrentEnchantedItem.m_pItemData) {
        pMobile->SetCurrentMagicFromSourceCombo(0, 0);
        pMobile->SetCurrentMagicFromEquipmentStack(0);
        pMobile->m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
        if (pMobile == g_pWorldController->GetMobilePlayer()) {
            UI_SetHudMagicText("", (const char*)g_pWorldController->GetGameSettingValue(GMST_sNone), 0);
            UI_UpdateCurrentMagicFillBar(0, 1, -1.0f, -1.0f, -1.0f);
        }
    }

    ItemData* pRemoved = 0;
    if (bIgnoreItemData) {
        pRemoved = RemoveItem(pMobile, pObject, 0);
    } else {
        RemoveItemCount(pMobile, pObject, pItemData, iCount, false);
    }
    if (pRemoved) pItemData = pRemoved;

    // The placed object can be a different denomination from the inventory item.
    PhysicalObject* pPhysical = (PhysicalObject*)pObject;
    bool bCellCreated = false;
    Cell* pCell = g_pDataHandler->m_pCurrentInteriorCell;
    if (!pCell) {
        pCell = ((ExteriorCellSource*)g_pDataHandler->GetNonDynamicData())->GetOrCreateExteriorCell(
            (const NiPoint3&)kPosition, &bCellCreated);
    }
    NiNode* pStaticRoot = pCell->GetOrCreateStaticObjectsRoot();

    bool bMultiple = true;
    if ((unsigned int)iCount <= 1) bMultiple = false;
    Reference* pReference = new Reference;
    if (pItemData) pReference->ReplaceAttachedItemData(pItemData);

    // Pick the largest pile whose value fits the number of coins.
    if (pPhysical == g_pGoldItem) {
        unsigned int uiCoins = pItemData ? pItemData->m_iCount : iCount;
        int i;
        for (i = 1; i < 5; ++i) {
            unsigned int uiValue = g_akGoldPiles[i].m_iValue;
            if (uiCoins == uiValue) {
                pPhysical = (PhysicalObject*)g_akGoldPiles[i].m_pObject;
                break;
            }
            if (uiCoins < uiValue) {
                pPhysical = (PhysicalObject*)g_akGoldPiles[i - 1].m_pObject;
                break;
            }
        }
        if (i >= 5) pPhysical = (PhysicalObject*)g_akGoldPiles[4].m_pObject;
    }
    if (bMultiple && !pItemData) {
        ItemData* pData = CreateItemData(pPhysical);
        pData->m_pOwner = 0;
        pData->m_pRequirement = 0;
        pData->m_iCount = iCount;
        pReference->ReplaceAttachedItemData(pData);
    }

    Reference* pSource = 0;
    if (pMobile) pSource = pMobile->m_pReference;
    g_pWorldController->PlayItemUpDownSound(pPhysical, 1, pSource);
    g_pDataHandler->m_pNonDynamicData->PlaceReference(pPhysical, &kPosition, &kOrientation,
        bCellCreated, pReference, pCell);
    float fLift = (float)fabs(pPhysical->GetBoundingBoxMin().z);
    if (fLift < 128.0f) kPosition.z += fLift;
    pReference->m_kPosition = kPosition;
    NODE_TRANSFORM(pReference->GetSceneGraphNode())->SetLocalPosition(kPosition);

    if (g_pWorldController->GetMobilePlayer()) {
        NiPoint3* pPlayer = &g_pWorldController->GetMobilePlayer()->m_pReference->m_kPosition;
        Vector3 kDifference;
        kDifference.Set(pPlayer->x - kPosition.x, pPlayer->y - kPosition.y, pPlayer->z - kPosition.z);
        float fDistance = (float)kDifference.GetLength();
        if (fDistance > 232000000.0f) {
            bool bOldSuppress = g_bSuppressWarningDialog;
            char* pcWarning = g_kThreadSafeStringBuffer.Get();
            g_bSuppressWarningDialog = true;
            sprintf(pcWarning, "DropObjectInWorld tried to place object '%s' too far!\n"
                "pos = (%.2f, %.2f, %.2f)\nlift = %.2f\nBoundMin =  (%.2f, %.2f, %.2f)",
                pReference->GetObjectID(), kPosition.x, kPosition.y, kPosition.z, fLift,
                pPhysical->GetBoundingBoxMin().x,
                pPhysical->GetBoundingBoxMin().y,
                pPhysical->GetBoundingBoxMin().z);
            ReportWarning(pcWarning);
            g_bSuppressWarningDialog = bOldSuppress;
            (NiPoint3&)kPosition = g_pWorldController->GetMobilePlayer()->m_pReference->m_kPosition;
        }
    }

    pCell->GetTemporaryRefs()->PushBack(pReference);
    pReference->SetObjectModified(true);
    g_pDataHandler->AttachReferenceToCellRoots(pReference, pStaticRoot, pCell->GetOrCreatePickObjectsRoot(), 0);
    NiNode* pNode = pReference->GetSceneGraphNode();
    NODE_TRANSFORM(pNode)->SetLocalRotation(pReference->GetRotationMatrix(false));
    if (pPhysical->m_kObjectType.Get() == OBJECT_TYPE_LIGHT) {
        if (g_pDataHandler->m_pCurrentInteriorCell)
            pReference->AttachDynamicLightToCell(g_pDataHandler->m_pCurrentInteriorCell);
        else g_pDataHandler->UpdateAllLights();
    } else {
        g_pDataHandler->UpdateLightingForReference(pReference);
    }
}
