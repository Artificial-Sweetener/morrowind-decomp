// TES3::Inventory: the stacks of an actor's or container's items.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/apparatus.h>
#include <game/creature.h>
#include <game/faction.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/misc_item.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/weapon.h>
#include <game/world_controller.h>

enum {
    GMST_fSoulGemMult = 0x40C,
    GMST_sSoultrapSuccess = 0x36B
};

// Assign the filled gem to its inventory tile, splitting a stack if needed.
void UI_UpdateSoulGemTile(BaseObject* pObject, ItemData* pData);   // 0x005d23b0

// Deleted objects weigh nothing; restocking counts are negative.
float Inventory::CalculateContainedWeight() {
    float fWeight = 0.0f;
    if (!(m_ucFlags & 1)) return 0.0f;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        BaseObject* pObject = pStack->m_pObject;
        bool bDeleted = (pObject->m_uiObjectFlags >> 5) & 1;
        if (!bDeleted) fWeight += pObject->GetWeight() * abs(pStack->m_iCount);
    }
    return fWeight;
}

ItemStack* Inventory::FindItemStack(BaseObject* pObject) {
    if (m_ucFlags & 1) {
        for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
            ItemStack* pStack = (ItemStack*)p->m_pData;
            if (pStack->m_pObject == pObject) return pStack;
        }
        return 0;
    }
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (!_stricmp((const char*)pStack->m_pObject, pObject->GetObjectID())) return pStack;
    }
    return 0;
}

// The memset also wipes the stack list the constructor has just built, vtable
// included, as in the original.
Inventory::Inventory() {
    memset(this, 0, sizeof(Inventory));
    g_pcAnimGroupListName = "container object List";
    m_pInternalLight = 0;
    m_ucFlags = 0;
}

Inventory::~Inventory() {
    RemoveAllStacks();
    m_kItemStacks.Clear();
}

void Inventory::Clear() {
    RemoveAllStacks();
    m_kItemStacks.Clear();
}

int Inventory::GetIndexOf(BaseObject* pObject) {
    if (m_ucFlags & 1) {
        int iIndex = 0;
        for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; iIndex++, p = m_kItemStacks.GetNext()) {
            if (((ItemStack*)p->m_pData)->m_pObject == pObject) return iIndex;
        }
    }
    return -1;
}

int FindItemDataIndex(ItemDataArray* pArray, ItemData* pItemData) {
    if (pArray && pItemData) {
        for (int i = 0; i < (int)pArray->m_uiSize; i++) {
            if (pArray->m_pData[i] == pItemData) return i;
        }
    }
    return -1;
}

ItemData* Inventory::GetItemData(BaseObject* pObject, int iIndex) {
    ItemData* pResult = 0;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (pStack->m_pObject == pObject) {
            ItemDataArray* pArray = pStack->m_pVariables;
            if (pArray) pResult = pArray->m_pData[iIndex];
            break;
        }
    }
    return pResult;
}

void Inventory::CopyFrom(const Inventory* pFrom) {
    IteratedList* pList = (IteratedList*)&pFrom->m_kItemStacks;
    RemoveAllStacks();
    if (pFrom->m_ucFlags & 1) {
        m_ucFlags |= 1;
    } else {
        m_ucFlags &= ~1;
    }
    for (IteratedList::Node* p = pList->GetFirst(); p; p = pList->GetNext()) {
        if (m_ucFlags & 1) {
            AddStack((ItemStack*)p->m_pData);
        } else {
            AddStack((ItemStack*)p->m_pData);
        }
    }
    UpdateContentFlags();
}

bool Inventory::Contains(BaseObject* pObject) {
    if (m_ucFlags & 1) {
        for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
            if (((ItemStack*)p->m_pData)->m_pObject == pObject) return true;
        }
    }
    return false;
}

int Inventory::CountItemDataByCondition(int iCondition) {
    int iCount = 0;
    if (!(m_ucFlags & 1)) return 0;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemDataArray* pArray = ((ItemStack*)p->m_pData)->m_pVariables;
        if (pArray) {
            for (unsigned int i = 0; i < pArray->m_uiSize; i++) {
                ItemData* pItemData = pArray->m_pData[i];
                if (pItemData && pItemData->m_iSoul == iCondition) iCount++;
            }
        }
    }
    return iCount;
}

bool IsSoulGem(BaseObject* pObject) {
    if (pObject->m_kObjectType.Get() == 'RFER') pObject = ((Reference*)pObject)->m_pBaseObject;
    if (pObject->m_kObjectType.Get() == 'CSIM') {
        for (int i = 0; i < 6; i++) {
            if (pObject == g_akSoulGemData[i].m_pObject) return true;
        }
    }
    return false;
}

// Fixed-size chunk of an item in a container or on an actor (NPCO).
struct SavedItem {
    int m_iCount;                      // +0x00
    char m_szID[32];                   // +0x04
};
MW_ASSERT_SIZE(SavedItem, 0x24);

// Deleted objects are left out. A record's own items have no item data to save.
void Inventory::Save(TES3File* pFile, bool bSaveItemData) {
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        bool bDeleted = (pStack->m_pObject->m_uiObjectFlags >> 5) & 1;
        if (bDeleted) continue;
        SavedItem kItem;
        kItem.m_iCount = pStack->m_iCount;
        memset(kItem.m_szID, 0, sizeof(kItem.m_szID));
        strcpy(kItem.m_szID, pStack->m_pObject->GetObjectID());
        pFile->WriteChunkData('OCPN', &kItem, sizeof(kItem));
        if (!pStack->m_pVariables || !bSaveItemData) continue;
        unsigned int uiCount = pStack->m_pVariables->m_uiSize;
        for (unsigned int i = 0; i < uiCount; i++) {
            ItemData* pItemData = pStack->m_pVariables->m_pData[i];
            if (!pItemData) continue;
            pFile->WriteChunkData('XDIX', &i, 4);
            if (pItemData->m_pOwner) {
                if (((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get() == '_CPN') {
                    pFile->WriteChunkData('CPNX', ((BaseObject*)pItemData->m_pOwner)->GetObjectID(),
                        strlen(((BaseObject*)pItemData->m_pOwner)->GetObjectID()) + 1);
                    if (pItemData->m_pRequirement) {
                        pFile->WriteChunkData('BLGX', ((BaseObject*)pItemData->m_pRequirement)->GetObjectID(),
                            strlen(((BaseObject*)pItemData->m_pRequirement)->GetObjectID()) + 1);
                    }
                } else {
                    pFile->WriteChunkData('CAFX', ((Faction*)pItemData->m_pOwner)->m_acObjectID,
                        strlen(((Faction*)pItemData->m_pOwner)->m_acObjectID) + 1);
                    pFile->WriteChunkData('KNRX', &pItemData->m_pRequirement, 4);
                }
            }
            if (pItemData->m_pScript) {
                pFile->WriteChunkData('IRCS', ((Script*)pItemData->m_pScript)->GetObjectID(),
                    strlen(((Script*)pItemData->m_pScript)->GetObjectID()) + 1);
                if (pItemData->m_pVariables) {
                    pItemData->m_pVariables->Save(pFile, &((Script*)pItemData->m_pScript)->m_kHeader);
                }
            }
            if (pItemData->m_iSoul != (int)0xBF800000) {   // -1.0f: neither charge nor soul
                if (pStack->m_pObject->m_kObjectType.Get() == 'CSIM' && IsSoulGem(pStack->m_pObject)) {
                    if (pItemData->m_iSoul) {
                        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
                        strcpy(pcBuffer, ((BaseObject*)pItemData->m_iSoul)->GetObjectID());
                        pFile->WriteChunkData('LOSX', pcBuffer, strlen(pcBuffer) + 1);
                    }
                } else if (pStack->m_pObject->GetEnchantment() && pItemData->m_fCharge >= 0.0) {
                    pFile->WriteChunkData('GHCX', &pItemData->m_fCharge, 4);
                }
            }
            pFile->WriteChunkData('TLHX', &pItemData->m_iCondition, 4);
        }
    }
}

int Inventory::CountSoulGems() {
    int iCount = 0;
    if (!(m_ucFlags & 1)) return 0;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        if (IsSoulGem(((ItemStack*)p->m_pData)->m_pObject)) iCount++;
    }
    return iCount;
}

ItemStack* Inventory::FindStackByCondition(int iCondition) {
    if (m_ucFlags & 1) {
        for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
            ItemStack* pStack = (ItemStack*)p->m_pData;
            ItemDataArray* pArray = pStack->m_pVariables;
            if (pArray) {
                for (unsigned int i = 0; i < pArray->m_uiSize; i++) {
                    ItemData* pItemData = pArray->m_pData[i];
                    if (pItemData && pItemData->m_iSoul == iCondition) return pStack;
                }
            }
        }
    }
    return 0;
}

void Inventory::RemoveItemByCondition(MobileActor* pMobile, int iCondition) {
    if (m_ucFlags & 1) {
        for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
            ItemStack* pStack = (ItemStack*)p->m_pData;
            ItemDataArray* pArray = pStack->m_pVariables;
            if (pArray) {
                for (unsigned int i = 0; i < pArray->m_uiSize; i++) {
                    ItemData* pItemData = pArray->m_pData[i];
                    if (pItemData && pItemData->m_iSoul == iCondition) {
                        RemoveItemData(pMobile, pStack->m_pObject, pItemData);
                        return;
                    }
                }
            }
        }
    }
}

// The strongest ammunition for a bow or crossbow, by chop damage.
ItemStack* Inventory::FindBestAmmo(Weapon* pWeapon) {
    ItemStack* pBest = 0;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (pStack && pStack->m_pObject->m_kObjectType.Get() == 'OMMA') {
            Weapon* pAmmo = (Weapon*)pStack->m_pObject;
            int iDamage = pAmmo->m_ucChopMax;
            int iType = pWeapon->m_cWeaponType;
            switch (pAmmo->m_cWeaponType) {
            case 12:
                if (iType != 9) continue;
                break;
            case 13:
                if (iType != 10) continue;
                break;
            default:
                continue;
            }
            if (!pBest || iDamage > ((Weapon*)pBest->m_pObject)->m_ucChopMax) pBest = pStack;
        }
    }
    return pBest;
}

// The best apparatus of a type (mortar, alembic, ...), by quality.
Apparatus* Inventory::FindBestApparatus(int iType) {   // 0x0049b770
    Apparatus* pBest = 0;
    for (IteratedList::Node* p = m_kItemStacks.GetFirst(); p; p = m_kItemStacks.GetNext()) {
        if (!p) break;   // redundant, but the original tests the first node twice
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (pStack->m_pObject->m_kObjectType.Get() == 'APPA') {
            Apparatus* pApparatus = (Apparatus*)pStack->m_pObject;
            if (pApparatus->m_iType == iType && (!pBest || pBest->GetQuality() < pApparatus->GetQuality())) pBest = pApparatus;
        }
    }
    return pBest;
}

void RemoveItemDataFromStack(ItemStack* pStack, ItemData* pItemData, bool bDelete) {
    if (pStack && pStack->m_pVariables && pItemData) {
        for (int i = 0; i < (int)pStack->m_pVariables->m_uiSize; i++) {
            if (pStack->m_pVariables->m_pData[i] == pItemData) {
                pStack->m_pVariables->RemoveAt(i);
                break;
            }
        }
    }
    if (bDelete) delete pItemData;
}

// A gem without a soul has the unset charge (-1.0f) in this union.
// If the stack has more gems than instance records, the next slot is free.
static inline void FindEmptyGem(ItemStack* pStack, unsigned int& uiIndex) {
    ItemDataArray* pArray = pStack->m_pVariables;
    if (pArray) {
        for (unsigned int i = 0; i < pArray->m_uiSize; i++) {
            ItemData* pData = pArray->m_pData[i];
            if (pData->m_iSoul == (int)0xBF800000) {
                uiIndex = i;
                return;
            }
            uiIndex = pArray->m_uiSize < (unsigned int)abs(pStack->m_iCount) ? pArray->m_uiSize : -1;
        }
    } else uiIndex = 0;
}

// This accessor changes which parts of AddFirstEmpty VC6 inlines at each site.
static inline unsigned int GetGemDataCount(ItemDataArray* pArray) {
    return pArray->m_uiSize;
}

bool Inventory::TrapSoul(MobileActor* pVictim) {
    bool bSuccess = false;
    if (pVictim->IsDyingOrDeadAnim()) {
        ItemStack* pBest = 0;
        int iBestCapacity = -1;
        unsigned int uiBestIndex = 0;
        CreatureData* pStats = &((CreatureInstance*)pVictim->GetActorBase())->m_pCreature->m_kData;
        int iSoul = pStats->m_iSoul;
        IteratedList::Node* p = m_kItemStacks.GetFirst();
        if (p) {
            for (; p; p = m_kItemStacks.GetNext()) {
                ItemStack* pStack = (ItemStack*)p->m_pData;
                unsigned int uiIndex = 0;
                if (IsSoulGem(pStack->m_pObject)) {
                    FindEmptyGem(pStack, uiIndex);
                    if (uiIndex == -1) continue;
                    int iCapacity = (int)g_pWorldController->GetFloatGameSetting(GMST_fSoulGemMult)
                        * pStack->m_pObject->GetValue();
                    if ((iBestCapacity < 0 || iCapacity < iBestCapacity) && iCapacity >= iSoul) {
                        pBest = pStack;
                        iBestCapacity = iCapacity;
                        uiBestIndex = uiIndex;
                    }
                }
            }
            if (pBest) {
                ItemData* pData = 0;
                if (!pBest->m_pVariables) {
                    pData = new ItemData;
                    pBest->m_pVariables = new ItemDataArray;
                    pBest->m_pVariables->AddFirstEmpty(pData);
                } else if (uiBestIndex >= GetGemDataCount(pBest->m_pVariables)) {
                    pData = new ItemData;
                    pBest->m_pVariables->AddFirstEmpty(pData);
                } else {
                    pData = pBest->m_pVariables->m_pData[uiBestIndex];
                }

                Actor* pActor = pVictim->GetActorBase();
                if (pActor->IsActorInstance()) pData->m_iSoul = (int)pActor->GetBaseActor();
                else pData->m_iSoul = (int)pActor;
                UI_UpdateSoulGemTile(pBest->m_pObject, pData);
                g_pWorldController->m_pInventoryData->ClearIcons(TILE_TYPE_INVENTORY);
                g_pWorldController->m_pInventoryData->AddInventoryItems(this, TILE_TYPE_INVENTORY);
                UI_UpdateInventoryTiles();
                UI_UpdateInventoryWindowTitle();
                bSuccess = true;
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sSoultrapSuccess), 0, true);
            } else return false;
        }
    }
    return bSuccess;
}
