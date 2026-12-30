// Turning the names in a loaded inventory into the objects they name.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/faction.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

// While loading, the nocked projectile is the position of its item in the
// inventory plus one, or 0. The item at iRemoved is gone.
static inline void DropPosition(MobileProjectile*& rpNocked, int iRemoved) {
    int iPosition = (int)rpNocked - 1;
    if (iPosition > iRemoved) iPosition--;
    else if (iPosition == iRemoved) iPosition = -1;
    rpNocked = (MobileProjectile*)(iPosition + 1);
}

static inline void RemoveAllData(ItemDataArray* pArray) {
    for (unsigned int i = 0; i < pArray->m_uiSize; i++) pArray->m_pData[i] = 0;
    pArray->m_uiSize = 0;
    pArray->m_uiFilled = 0;
}

// Drops the items that no longer exist, with a warning, and shifts what refers
// to the later ones by their position. pOwner is null for what is not an object.
void Inventory::ResolveItems(NonDynamicData* pData, Object* pOwner) {
    if (!(m_ucFlags & 1)) {
        if (m_kItemStacks.m_uiCount) {
            bool bPlayer = false;
            if (g_pDataHandler->m_pNonDynamicData->m_pPlayerSaveGame
                && g_pDataHandler->m_pNonDynamicData->m_pPlayerSaveGame->m_pBaseObject == pOwner) {
                g_kPlayerWeapons.RemoveAll();
                bPlayer = true;
            }
            int iIndex = 0;
            int iRemoved = 0;
            for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
                ItemStack* pStack = (ItemStack*)p->m_pData;
                BaseObject* pObject = pData->ResolveObject((const char*)pStack->m_pObject);
                if (!pObject) {
                    if (pOwner) ReportWarning("Item \"%s\" not found on \"%s\".\r\n", pStack->m_pObject, pOwner->GetObjectID());
                    else ReportWarning("Item \"%s\" not found in container.\r\n", pStack->m_pObject);
                    RemoveStack(pStack, false);
                    m_kItemStacks.RemoveNode(p);
                    if (pOwner) {
                        switch (pOwner->m_kObjectType.Get()) {
                        case 'AERC':
                        case 'CERC':
                        case '_CPN':
                        case 'CCPN': {
                            int iPosition = iIndex - iRemoved;
                            iRemoved++;
                            ((Actor*)pOwner)->RemoveEquipmentIndex(iPosition);
                            if (pOwner->IsActorInstance()) {
                                Reference* pReference = (Reference*)((Actor*)pOwner)->m_pReferenceToThis;
                                if (pReference) {
                                    MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
                                    if (pMobile) {
                                        DropPosition(pMobile->m_kActionData.m_pNockedProjectile, iPosition);
                                        DropPosition(pMobile->m_kActionBeforeCombat.m_pNockedProjectile, iPosition);
                                    }
                                }
                            }
                            break;
                        }
                        }
                    }
                } else {
                    free(pStack->m_pObject);
                    pStack->m_pObject = pObject;
                    if (bPlayer && pObject->m_kObjectType.Get() == 'PAEW' && !g_kPlayerWeapons.Contains(pStack)) {
                        g_kPlayerWeapons.AddTail(pStack);
                    }
                    if (pStack->m_pVariables) {
                        unsigned int uiCount = pStack->m_pVariables->m_uiSize;
                        for (unsigned int i = 0; i < uiCount; i++) {
                            ItemData* pItemData = pStack->m_pVariables->m_pData[i];
                            if (!pItemData) continue;
                            if (pItemData->m_pScript && pItemData->m_pScript != pObject->GetScript()) {
                                delete pItemData->m_pVariables;
                                pItemData->m_pScript = 0;
                                pItemData->m_pVariables = 0;
                            }
                            if (pItemData->m_pOwner) {
                                char* pcBuffer = g_kThreadSafeStringBuffer.Get();
                                strcpy(pcBuffer, (char*)pItemData->m_pOwner);
                                int iLast = strlen(pcBuffer) - 1;
                                free(pItemData->m_pOwner);
                                char cKind = pcBuffer[iLast];   // 'N' for an NPC, else a faction
                                pcBuffer[iLast] = 0;
                                if (cKind == 'N') {
                                    pItemData->m_pOwner = pData->ResolveObject(pcBuffer);
                                    if (!pItemData->m_pOwner) {
                                        ReportWarning("Could not find owner NPC '%s'.", pcBuffer);
                                        pItemData->m_pRequirement = 0;
                                    }
                                } else {
                                    pItemData->m_pOwner = pData->FindFaction(pcBuffer);
                                    if (!pItemData->m_pOwner) {
                                        ReportWarning("Could not find owner faction '%s'.", pcBuffer);
                                        pItemData->m_pRequirement = 0;
                                    }
                                }
                            }
                            Enchantment* pEnchantment = pObject->GetEnchantment();
                            if (pEnchantment && pEnchantment->m_usMaxCharge != pItemData->m_fCharge) {
                                g_pWorldController->RechargerAddItem((Object*)pObject, pEnchantment, pItemData);
                            }
                        }
                        int iUsed = -1;   // the last one used, then the size
                        for (unsigned int j = 0; j < uiCount; j++) {
                            if (pStack->m_pVariables->m_pData[j]) iUsed = j;
                        }
                        iUsed++;
                        if (iUsed) {
                            pStack->m_pVariables->SetSize(iUsed);
                        } else {
                            RemoveAllData(pStack->m_pVariables);
                            delete pStack->m_pVariables;
                            pStack->m_pVariables = 0;
                        }
                    }
                }
                iIndex++;
            }
        }
        m_ucFlags |= 1;
    }
    Sort();
    UpdateContentFlags();
}
