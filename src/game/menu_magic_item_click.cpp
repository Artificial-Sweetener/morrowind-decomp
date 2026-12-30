// Ready an enchanted item from its entry in the magic menu.
#include <string>
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/magic_menu.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_Item;
extern UI_ID g_idMenuMagic_ItemData;
extern UI_ID g_idMenuMagic_Spell;
extern UI_ID g_idPartHelpMenu_originallocation;

void UI_SelectInventoryTile(InventoryTile* pTile, int iCount, Element* pElement);   // 0x005cbae0
bool UI_OnCharacterImageClick(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget);   // 0x005cb740
void UI_InventoryAddTile(int iUnknown, InventoryTile* pTile);
bool UI_QuickSlotSetItemData(void* pItemData);
void UI_MagicMenu_UpdateEnchantedItemSelection();
// This caller passes two extra arguments that the highlight routine ignores.
void UI_HighlightMagicEntry(Element* pSelected, int iProperty, UI_ID id);   // 0x005e1ab0

struct ElementStringSink {
    void SetTextValue(std::string strText);   // 0x00580d20
};

// The extra inline call for the title keeps std::string::_Tidy and _Eos out of line.
static inline void SetElementText(Element* pElement, const char* pcText) {
    ((ElementStringSink*)pElement)->SetTextValue(pcText);
}

static inline void SetMagicMenuTitle(Element* pElement, const char* pcText) {
    SetElementText(pElement, pcText);
}

static inline EquipmentStack* GetEquippedItem(BaseObject* pItem, ItemData* pItemData) {
    Actor* pActor = g_pWorldController->GetMobilePlayer()->GetNPCInstance();
    return pActor->GetEquippedItemExact(pItem, pItemData);
}

static inline MagicEffect* GetFirstEffect(Enchantment* pEnchantment) {
    NonDynamicData* pData = g_pDataHandler->GetNonDynamicData();
    return pData->GetMagicEffect(pEnchantment->m_akEffects[0].m_sEffectID);
}

static inline void SetCurrentMagic(BaseObject* pItem) {
    Enchantment* pEnchantment = pItem->GetEnchantment();
    g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromSourceCombo(pEnchantment, 0);
}

static inline InventoryTile* GetOriginTile(Element* pHelp) {
    PropertyKey kOrigin;
    kOrigin.m_id = g_idPartHelpMenu_originallocation;
    return (InventoryTile*)pHelp->GetProperty(kOrigin, 8, 0, 0).m_pPointer;
}

bool __cdecl UI_MagicMenuItemClick(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget) {   // 0x005e2060
    bool bRefresh = false;
    bool bTemporary = false;
    if (UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON) || !pSource) return true;
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return true;
    pMenu->TimingUpdate();

    PropertyKey kItem = *(PropertyKey*)&g_idMenuMagic_Item;
    BaseObject* pItem = (BaseObject*)pSource->GetProperty(kItem, 8, 0, 0).m_pPointer;
    PropertyKey kData = *(PropertyKey*)&g_idMenuMagic_ItemData;
    ItemData* pItemData = (ItemData*)pSource->GetProperty(kData, 8, 0, 0).m_pPointer;

    if (pItem) {
        const char* pcName = pItem->GetName();
        EquipmentStack* pStack = 0;

        if (pItemData) {
            pStack = GetEquippedItem(pItem, pItemData);
            if (!pStack && pItem->m_kObjectType.Get() != OBJECT_TYPE_BOOK) {
                InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileExact(
                    pItem, pItemData, TILE_TYPE_INVENTORY);
                if (pTile) {
                    UI_SelectInventoryTile(pTile, 1, pTile->m_pElement);
                    UI_OnCharacterImageClick(pTile->m_pElement, 0, 0, 0, pTile->m_pElement);
                }
                pStack = GetEquippedItem(pItem, pItemData);
            }
        } else if (pItem->m_kObjectType.Get() != OBJECT_TYPE_BOOK) {
            InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTileExact(pItem, 0, TILE_TYPE_INVENTORY);
            InventoryTile* pOrigin = 0;
            if (pTile) {
                UI_SelectInventoryTile(pTile, 1, pTile->m_pElement);
                pOrigin = GetOriginTile(UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON));
                UI_OnCharacterImageClick(pTile->m_pElement, 0, 0, 0, pTile->m_pElement);
                Element* pHelp = UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON);
                if (pHelp) {
                    pOrigin = GetOriginTile(pHelp);
                    UI_InventoryAddTile(1, pOrigin);
                }
                if (pOrigin) UI_QuickSlotSetItemData(pOrigin->m_pItemData);
            }
            // The original assumes an origin tile even if FindTileExact failed.
            pItemData = pOrigin->m_pItemData;
            bRefresh = true;
            pStack = GetEquippedItem(pItem, pItemData);
        } else {
            // A book without item data needs a temporary stack for the selection.
            pStack = new EquipmentStack;
            pStack->m_pItemData = 0;
            pStack->m_pObject = pItem;
            bTemporary = true;
            bRefresh = true;
        }

        SetMagicMenuTitle(pMenu, pcName);
        if (UI_FindMenu(g_idMenuMulti)) {
            Enchantment* pEnchantment = pItem->GetEnchantment();
            if (pEnchantment && pStack) {
                MagicEffect* pEffect = GetFirstEffect(pEnchantment);
                UI_UpdateCurrentMagicFromEquipmentStack(pEffect->m_szIcon, (void*)pcName, pStack);

                if (pStack->m_pItemData && pEnchantment->GetBlock()) {
                    int iCharge = FloatToInt(pStack->m_pItemData->m_fCharge);
                    UI_UpdateCurrentMagicFillBar(iCharge, pEnchantment->m_usMaxCharge, 0.5f, 1.0f, 0.5f);
                } else if (pEnchantment->GetBlock()) {
                    UI_UpdateCurrentMagicFillBar(pEnchantment->m_usMaxCharge, pEnchantment->m_usMaxCharge, 0.5f, 1.0f, 0.5f);
                }
            } else {
                UI_SetHudMagicText(g_szEmptyString, pcName, 0);
                UI_UpdateCurrentMagicFillBar(0, 1, -1.0f, -1.0f, -1.0f);
            }
        }

        g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromEquipmentStack(pStack);
        if (bTemporary) delete pStack;
        SetCurrentMagic(pItem);
    }

    pMenu->PerformLayout(1);
    UI_UpdateInventoryWindowTitle();
    if (bRefresh) UI_UpdateContainerContents(0);
    UI_MagicMenu_UpdateEnchantedItemSelection();
    UI_HighlightMagicEntry(pSource, UI_PROPERTY_NULL, g_idMenuMagic_Spell);
    return true;
}
