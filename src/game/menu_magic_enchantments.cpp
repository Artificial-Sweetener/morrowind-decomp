// The magic menu's enchanted items. Each entry has a name, cost and charge.
#include <stdio.h>
#include <game/actor.h>
#include <game/armor.h>
#include <game/body_part_manager.h>
#include <game/clothing.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/magic_menu.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/race.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_item_names;
extern UI_ID g_idMenuMagic_item_costs;
extern UI_ID g_idMenuMagic_item_percents;
extern UI_ID g_idMenuMagic_Item;
extern UI_ID g_idMenuMagic_ItemData;

extern "C" void UI_CreatePartTextSelect();
void UI_SortItemStacksByName(IteratedList*);
void UI_SetPartSelectState2(Element*, bool);
void UI_SetPartSelectState4(Element*, bool);
void TES3_ui_updateTextSelectColorForState(Element*, int, int, int, Element*);
void UpdateStatsScrollPane(Element*, int, int, int, Element*);
bool UI_ShowMagicItemHelp(Element*, int, int, int, Element*);   // 0x005e4f60

static inline bool IsPlayerBeast() {
    return ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC->GetRace()->GetBeast();
}

static inline bool IsEquipped(BaseObject* pObject, ItemData* pData) {
    IteratedList* pList = &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kEquipment;
    for (IteratedList::Node* p = pList->GetFirst(); p; p = pList->GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)p->m_pData;
        if (pStack->m_pObject == pObject && pStack->m_pItemData == pData) return true;
    }
    return false;
}

static inline Element* CreateEntry(Element* pColumn) {
    return pColumn->CreateWidget(UI_PROPERTY_NULL, (int)UI_CreatePartTextSelect, 0);
}

static inline void SetHandlers(Element* pEntry) {
    pEntry->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowMagicItemHelp, 0x20);
    pEntry->SetProperty(UI_PROPERTY_CLICK, (int)UI_MagicMenuItemClick, 0x20);
}

static inline void SetStackEntry(Element* pEntry, ItemStack* pStack, unsigned int i, bool bEquipped, bool bCurrent) {
    PropertyValue kObject;
    kObject.m_pPointer = pStack->m_pObject;
    pEntry->SetProperty((unsigned short)g_idMenuMagic_Item, kObject, 8);
    PropertyValue kData;
    kData.m_pPointer = pStack->m_pVariables->m_pData[i];
    pEntry->SetProperty((unsigned short)g_idMenuMagic_ItemData, kData, 8);
    SetHandlers(pEntry);
    if (!bEquipped) UI_SetPartSelectState2(pEntry, true);
    if (bCurrent) UI_SetPartSelectState4(pEntry, true);
    TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);
}

static inline void SetPlainEntry(Element* pEntry, ItemStack* pStack) {
    PropertyValue kObject;
    kObject.m_pPointer = pStack->m_pObject;
    pEntry->SetProperty((unsigned short)g_idMenuMagic_Item, kObject, 8);
    PropertyValue kEmpty;
    kEmpty.m_iInteger = 0;
    pEntry->SetProperty((unsigned short)g_idMenuMagic_ItemData, kEmpty, 1);
    SetHandlers(pEntry);
}

static inline void SetPlainSelection(Element* pEntry, bool bCurrent) {
    if (bCurrent) UI_SetPartSelectState4(pEntry, true);
    else UI_SetPartSelectState2(pEntry, true);
    TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);
}

void UI_UpdateContainerContents(int iSort) {   // 0x005e3070
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;
    pMenu->TimingUpdate();
    Element* pNames = pMenu->Get58(g_idMenuMagic_item_names);
    Element* pCosts = pMenu->Get58(g_idMenuMagic_item_costs);
    Element* pCharges = pMenu->Get58(g_idMenuMagic_item_percents);
    Element* pEntry = 0;
    char* pcText = g_kThreadSafeStringBuffer.Get();
    g_kMagicMenuItems.RemoveAll();
    pNames->DestroyChildren();
    pCosts->DestroyChildren();
    pCharges->DestroyChildren();

    EquipmentStack* pCurrent = &g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem;
    if ((unsigned char)iSort)
        UI_SortItemStacksByName(g_pWorldController->GetMobilePlayer()->m_pNPCInstance->GetItemStacks());
    IteratedList* pStacks = g_pWorldController->GetMobilePlayer()->m_pNPCInstance->GetItemStacks();
    for (IteratedList::Node* p = pStacks->GetFirst(); p; p = pStacks->GetNext()) {
        bool bAllowed = true;
        // The original tests the node again on entry to the loop.
        if (!p) continue;
        ItemStack* pStack = (ItemStack*)p->m_pData;
        if (IsPlayerBeast()) {
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_ARMOR) {
                Armor* pArmor = (Armor*)pStack->m_pObject;
                for (int i = 0; i < 7; i++) {
                    if (pArmor->m_akParts[i].m_cPart == BODY_PART_HEAD) bAllowed = false;
                }
                for (i = 0; i < 7; i++) {
                    if (pArmor->m_akParts[i].m_cPart == BODY_PART_LEFT_FOOT ||
                        pArmor->m_akParts[i].m_cPart == BODY_PART_RIGHT_FOOT) bAllowed = false;
                }
            } else if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING) {
                WearablePart* pPart = ((Clothing*)pStack->m_pObject)->m_akParts;
                for (int i = 0; i < 7; i++, pPart++) {
                    if (pPart->m_cPart == BODY_PART_RIGHT_FOOT ||
                        pPart->m_cPart == BODY_PART_LEFT_FOOT) bAllowed = false;
                }
            }
            if (!bAllowed) continue;
        }
        if (!pStack->m_pObject->GetEnchantment() ||
            pStack->m_pObject->GetEnchantment()->m_ucCastType == ENCHANTMENT_CAST_CONSTANT ||
            pStack->m_pObject->GetEnchantment()->m_ucCastType == ENCHANTMENT_CAST_ON_STRIKE) continue;
        Enchantment* pEnchantment = pStack->m_pObject->GetEnchantment();
        if (pStack->m_pVariables) {
            // Individual instances carry their own charge and equipment state.
            int i = 0;
            for (; i < pStack->m_pVariables->m_uiSize; i++) {
                bool bEquipped = IsEquipped(pStack->m_pObject, pStack->m_pVariables->m_pData[i]);
                bool bCurrent = false;
                if (pCurrent->m_pObject == pStack->m_pObject &&
                    pCurrent->m_pItemData == pStack->m_pVariables->m_pData[i])
                    bCurrent = true;

                pEntry = CreateEntry(pNames);
                g_kMagicMenuItems.AddTail(pEntry);
                pEntry->SetText(pStack->m_pObject->GetName());
                SetStackEntry(pEntry, pStack, i, bEquipped, bCurrent);

                int iCost = pEnchantment->m_usChargeCost;
                float fScale = (110.0f - g_pWorldController->GetMobilePlayer()->GetSkillValue(SKILL_ENCHANT)) * 0.01f;
                int iUseCost = (int)(fScale * iCost);
                if (iUseCost < 1) iUseCost = 1;
                sprintf(pcText, "%d", iUseCost);
                pEntry = CreateEntry(pCosts);
                pEntry->SetText(pcText);
                SetStackEntry(pEntry, pStack, i, bEquipped, bCurrent);

                sprintf(pcText, "/%i", (int)pStack->m_pVariables->m_pData[i]->m_fCharge);
                pEntry = CreateEntry(pCharges);
                pEntry->SetText(pcText);
                SetStackEntry(pEntry, pStack, i, bEquipped, bCurrent);
            }

            if (i == pStack->m_iCount) continue;
            // For the rest of the stack the original compares the first slot past m_uiSize.
            bool bCurrent = false;
            EquipmentStack* pEquipped = &g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem;
            if (pEquipped->m_pObject == pStack->m_pObject &&
                pEquipped->m_pItemData == pStack->m_pVariables->m_pData[i])
                bCurrent = true;
            for (; i < pStack->m_iCount; i++) {
                Enchantment* pEnchantment = pStack->m_pObject->GetEnchantment();
                pEntry = CreateEntry(pNames);
                g_kMagicMenuItems.AddTail(pEntry);
                pEntry->SetText(pStack->m_pObject->GetName());
                SetPlainEntry(pEntry, pStack);
                UI_SetPartSelectState2(pEntry, true);
                TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);
                if (pEnchantment == g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_pEnchantment)
                    pMenu->SetProperty((unsigned short)g_idMagicSelectedProperty, (int)pEntry, 8);
                if (bCurrent) UI_SetPartSelectState4(pEntry, true);

                int iCost = pEnchantment->m_usChargeCost;
                if (iCost < 1) iCost = 1;
                float fScale = (110.0f - g_pWorldController->GetMobilePlayer()->GetSkillValue(SKILL_ENCHANT)) * 0.01f;
                sprintf(pcText, "%d", (int)(iCost * fScale));
                pEntry = CreateEntry(pCosts);
                pEntry->SetText(pcText);
                SetPlainEntry(pEntry, pStack);
                UI_SetPartSelectState2(pEntry, true);
                if (bCurrent) UI_SetPartSelectState4(pEntry, true);
                TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);

                sprintf(pcText, "/%i", pStack->m_pObject->GetEnchantment()->m_usMaxCharge);
                pEntry = CreateEntry(pCharges);
                pEntry->SetText(pcText);
                SetPlainEntry(pEntry, pStack);
                UI_SetPartSelectState2(pEntry, true);
                TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);
            }
        } else {
            // Untracked books occupy one row with both values set to 100.
            for (int i = 0; i < pStack->m_iCount; i++) {
                bool bBook = false;
                if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_BOOK) {
                    i = pStack->m_iCount;
                    bBook = true;
                }
                Enchantment* pEnchantment = pStack->m_pObject->GetEnchantment();
                EquipmentStack* pEquipped = &g_pWorldController->GetMobilePlayer()->m_kCurrentEnchantedItem;
                bool bCurrent = false;
                if (pEquipped->m_pObject == pStack->m_pObject && !pEquipped->m_pItemData) bCurrent = true;

                pEntry = CreateEntry(pNames);
                g_kMagicMenuItems.AddTail(pEntry);
                pEntry->SetText(pStack->m_pObject->GetName());
                SetPlainEntry(pEntry, pStack);
                SetPlainSelection(pEntry, bCurrent);

                // This path uses integer division before multiplying by the maximum charge.
                int iCharge = pEnchantment->m_usMaxCharge;
                int iCost = (110 - (int)g_pWorldController->GetMobilePlayer()->GetSkillValue(SKILL_ENCHANT))
                    / 100 * iCharge;
                if (iCost < 1) iCost = 1;
                if (bBook) iCost = 100;
                sprintf(pcText, "%i", iCost);
                pEntry = CreateEntry(pCosts);
                pEntry->SetText(pcText);
                SetPlainEntry(pEntry, pStack);
                SetPlainSelection(pEntry, bCurrent);

                int iMaxCharge = pEnchantment->m_usMaxCharge;
                if (bBook) iMaxCharge = 100;
                sprintf(pcText, "/%i", iMaxCharge);
                pEntry = CreateEntry(pCharges);
                pEntry->SetText(pcText);
                SetPlainEntry(pEntry, pStack);
                SetPlainSelection(pEntry, bCurrent);
            }
        }
    }
    pMenu->PerformLayout(1);
    UpdateStatsScrollPane(pEntry, UI_PROPERTY_NULL, 0, 0, pEntry);
}
