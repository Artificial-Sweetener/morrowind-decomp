// An enchanter takes back an item or soul gem stolen from them or their faction.
#include <game/actor.h>
#include <game/faction.h>
#include <game/item_data.h>
#include <game/menu_dialog.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment_Item;
extern UI_ID g_idMenuEnchantment_SoulGem;

MobileActor* UI_GetServiceActor();
void UI_ReportStolenEnchantingItem(PhysicalObject* pItem, int iUnused);   // 0x005c7020
bool UI_CancelEnchantment(Element*, int, int, int, Element*);             // 0x005c32f0

static inline void* GetPointer(Element* pSlot, PropertyKey kKey) {
    PropertyValue kValue;
    kValue = pSlot->GetProperty(*(int*)&kKey, 8, 0, 0);
    return kValue.m_pPointer;
}

// Both slots store the object under the soul gem key and the stack data under the item key.
static inline PhysicalObject* GetItem(Element* pSlot) {
    PropertyKey kGem;
    kGem.m_id = g_idMenuEnchantment_SoulGem;
    return (PhysicalObject*)GetPointer(pSlot, kGem);
}

static inline ItemData* GetItemData(Element* pSlot) {
    return (ItemData*)GetPointer(pSlot, *(PropertyKey*)&g_idMenuEnchantment_Item);
}

// The direct typed read gives VC6 a separate register for the gem data.
static inline ItemData* GetGemData(Element* pSlot) {
    PropertyKey kKey = *(PropertyKey*)&g_idMenuEnchantment_Item;
    return (ItemData*)pSlot->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline void TakeItem(MobileActor* pMerchant, NPCInstance* pNPC, PhysicalObject* pItem,
                            ItemData** ppData, ItemData*& pData) {
    pNPC->m_kInventory.AddItem(pMerchant, pItem, 1, false, ppData);
    Actor* pPlayer = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
    pPlayer->m_kInventory.RemoveItemCount(g_pWorldController->GetMobilePlayer(), pItem, pData, 1, false);
}

static __forceinline void FinishService(Element& kMenu, NPCInstance* pNPC, PhysicalObject* pItem, Element* pSlot) {
    PropertyValue kEmpty;
    kEmpty.m_iInteger = 0;
    pSlot->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Item, kEmpty, 1);
    kEmpty.m_iInteger = 0;
    pSlot->SetProperty((Property)(unsigned short)g_idMenuEnchantment_SoulGem, kEmpty, 1);
    UI_ReportStolenEnchantingItem(pItem, 0);
    BaseObject* pOwner = pNPC->m_pNPC;
    UI_GetServiceActor()->m_kActionData.m_pStolenFromFactionOrNPC = pOwner;
    UI_CancelEnchantment(&kMenu, 0, 0, 0, &kMenu);
    UI_DialogueByeClick(UI_FindMenu(g_idMenuDialog), 0, 0, 0, UI_FindMenu(g_idMenuDialog));
}

static __forceinline bool TryService(Element& kMenu) {
    MobileActor* pMerchant = UI_GetServiceActor();
    if (pMerchant->m_cActorType == ACTOR_TYPE_NPC) {
        NPCInstance* pNPC = (NPCInstance*)UI_GetServiceActor()->GetActorBase();
        Element* pSlot = kMenu.Get58(g_idMenuEnchantment_Item);
        PhysicalObject* pItem = GetItem(pSlot);
        ItemData* pData = GetItemData(pSlot);
        if (pItem) {
            if (pItem->GetStolenFlag(pNPC->m_pNPC) || pItem->GetStolenFlag(pNPC->GetFaction())) {
                TakeItem(pMerchant, pNPC, pItem, &pData, pData);
                FinishService(kMenu, pNPC, pItem, pSlot);
                return true;
            }

            // AddItem may replace the pointer. This path removes the original stack entry.
            {
                ItemData* pCopy = pData;
                if (pCopy && pCopy->m_pOwner &&
                    (pCopy->m_pOwner == pNPC->m_pNPC || pCopy->m_pOwner == pNPC->GetFaction())) {
                    TakeItem(pMerchant, pNPC, pItem, &pCopy, pData);
                    FinishService(kMenu, pNPC, pItem, pSlot);
                    return true;
                }
            }

            pSlot = kMenu.Get58(g_idMenuEnchantment_SoulGem);
            PhysicalObject* pGem = GetItem(pSlot);
            pData = GetGemData(pSlot);
            if (!pGem) return false;

            BaseObject* pVictim = pNPC->m_pNPC;
            if (pGem->GetStolenFlag(pVictim) || pGem->GetStolenFlag(pNPC->GetFaction())) {
                TakeItem(pMerchant, pNPC, pGem, &pData, pData);
                FinishService(kMenu, pNPC, pGem, pSlot);
                return true;
            } else {
                if (!pData) return false;
                void** ppOwner = &pData->m_pOwner;
                if (!*ppOwner || (*ppOwner != pNPC->m_pNPC && *ppOwner != pNPC->GetFaction())) return false;
                TakeItem(pMerchant, pNPC, pGem, &pData, pData);
                FinishService(kMenu, pNPC, pGem, pSlot);
                return true;
            }
        }
    }
    return false;
}

bool UI_EnchantingServiceTookItem() {
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    bool bTaken;
    if (pMenu) bTaken = TryService(*pMenu);
    else bTaken = false;
    return bTaken;
}
