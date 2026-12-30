// Selecting or returning an item in the enchanting menu.
#include <stdio.h>
#include <string.h>
#include <string>
#include <game/asset_files.h>
#include <game/book.h>
#include <game/inventory_data.h>
#include <game/object_type.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment_Item;
extern UI_ID g_idMenuEnchantment_SoulGem;
extern UI_ID g_idMenuEnchantment_EnchantmentCharge;
extern UI_ID g_idMenuEnchantment_SpellName;
extern UI_ID g_idMenuEnchantment_soulcharge;
extern UI_ID g_idPartHelpMenu_object;
extern UI_ID g_idPartHelpMenu_extra;
extern UI_ID g_idPartHelpMenu_originallocation;
extern char g_szIconPathFormat[];
extern char g_szIconsDir[];
extern char g_szDefaultIconFormat[];
extern char g_szFormatInt775D8C[];
extern char g_szSoulGemImage[]; // 0x007b6c14: "soulgemimage"
extern char g_szZeroText[];     // 0x0078637c: "0"

bool UI_InventoryOnUpdateDrag(Element* pElement, int iB, int iC, int iD, Element* pSource);
void UI_InventoryAddTile(int iUnknown, InventoryTile* pTile);
void UI_EnchantCastTypeClick(int iA, int iB, int iC, int iD, int iE);
bool UI_EnchantmentItemEvent(int iA, int iB, int iC, int iD, Element* pElement);
void UI_SetTextWithCursor(Element* pInput, std::string strText); // 0x0064ac70: working name

struct ElementStringSink {
    void SetTextValue(std::string strText); // 0x00580d20
};

// Sharing the allocator by reference gives VC6 the original addressing order
// for the terminating byte of the soul charge text.
static inline void SetElementText(Element* pElement, const char* pcText, const std::allocator<char>& kAllocator) {
    ((ElementStringSink*)pElement)->SetTextValue(std::string(pcText, kAllocator));
}

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

static inline void* GetPointer(Element* pElement, PropertyKey id) {
    return pElement->GetProperty(id, 8, 0, 0).m_pPointer;
}

static inline void* GetPointer(Element* pElement, UI_ID id) {
    return pElement->GetProperty(id, 8, 0, 0).m_pPointer;
}

static inline void ShowMessage(int iSetting) {
    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(iSetting), 0, true);
}

static inline void ClearField(Element* pField, UI_ID id) {
    pField->SetProperty((Property)(unsigned short)id, ValueOf(0), 1);
}

static inline InventoryData* Inventory() { return g_pWorldController->m_pInventoryData; }

static inline bool IsEnchantable(BaseObject* pObject) {
    bool bAllowed = true;
    switch (pObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_ENCHANTMENT:
    case OBJECT_TYPE_PROBE:
    case OBJECT_TYPE_REPAIR_TOOL:
    case OBJECT_TYPE_MISC_ITEM:
    case OBJECT_TYPE_LIGHT:
    case OBJECT_TYPE_AMMO:
    case OBJECT_TYPE_INGREDIENT:
        bAllowed = false;
        break;
    case OBJECT_TYPE_APPARATUS: bAllowed = false; break;
    case OBJECT_TYPE_ALCHEMY: bAllowed = false; break;
    case OBJECT_TYPE_LOCKPICK: bAllowed = false; break;
    case OBJECT_TYPE_BOOK:
        if (!((Book*)pObject)->m_iBookType) return false;
        break;
    }
    if (pObject->GetEnchantment()) bAllowed = false;
    return bAllowed;
}

static inline Element* ClearGemCharge(Element* pMenu) {
    Element* pCharge = pMenu->Get58(g_idMenuEnchantment_soulcharge);
    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_soulcharge, ValueOf(0), 1);
    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, ValueOf(0), 1);
    return pCharge;
}

static inline void ResetGemText(Element* pCharge, const std::allocator<char>& kAllocator) {
    SetElementText(pCharge, g_szZeroText, kAllocator);
}

static inline void ClearItemCharge(Element* pMenu) {
    pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Item, ValueOf(0), 1);
    Element* pCharge = pMenu->Get58(g_idMenuEnchantment_EnchantmentCharge);
    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_EnchantmentCharge, ValueOf(0), 1);
    ((ElementStringSink*)pCharge)->SetTextValue(g_szZeroText);
}

static inline void RestoreTile(InventoryTile* pTile) {
    pTile->m_iTileType = TILE_TYPE_INVENTORY;
}

// Keeping the two formats and the intervening property write together affects
// which string operations VC6 inlines in the four text updates below.
static inline int PrepareCharge(Element* pCharge, char* pcBuffer, BaseObject* pObject) {
    int iCapacity = pObject->GetEnchantCapacity();
    int iCharge = (int)(g_pWorldController->GetFloatGameSetting(0x41F) * iCapacity);
    sprintf(pcBuffer, g_szFormatInt775D8C, iCharge);
    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_EnchantmentCharge, iCharge, 1);
    sprintf(pcBuffer, g_szFormatInt775D8C, iCharge);
    return iCharge;
}

bool UI_EnchantItemClick(int iA, int iB, int iC, int iD, Element* pSource) {
    std::allocator<char> kAllocator;
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (pMenu) {
        Element* pSlot = pMenu->Get58(g_idMenuEnchantment_Item);
        pMenu->TimingUpdate();
        if (pSlot) {
            Element* pCursor = UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON);
            if (pCursor) {
                BaseObject* pObject = (BaseObject*)GetPointer(pCursor, g_idPartHelpMenu_object);
                ItemData* pData = (ItemData*)GetPointer(pCursor, g_idPartHelpMenu_extra);
                InventoryTile* pTile = (InventoryTile*)GetPointer(pCursor, g_idPartHelpMenu_originallocation);
                pTile->m_iTileType = TILE_TYPE_INVENTORY;
                if (pTile->m_iCount > 1) {
                    ShowMessage(0x296);
                    UI_InventoryOnUpdateDrag((Element*)iA, iB, iC, iD, pSource);
                    pMenu->PerformLayout(1);
                    return true;
                }

                if (!IsEnchantable(pObject)) goto finish;
                if (!pObject->GetEnchantment()) {
                    bool bEmpty = false;
                    if (!strlen(pObject->GetIconPath())) bEmpty = true;
                    sprintf(pcBuffer, g_szIconPathFormat, g_szIconsDir, pObject->GetIconPath());
                    if (!ResolveAssetPath(pcBuffer, 0) || bEmpty) {
                        sprintf(pcBuffer, g_szDefaultIconFormat, g_szIconsDir);
                        ResolveAssetPath(pcBuffer, 0);
                    }
                    pSlot->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
                    Element* pImage = pSlot->CreateImage(UI_RegisterID(g_szSoulGemImage), pcBuffer, false);
                    pImage->SetProperty(UI_PROPERTY_SCALE, ValueOf(UI_PROPERTY_TRUE), 0x10);
                    pImage->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(32), 1);
                    pImage->SetProperty(UI_PROPERTY_WIDTH, ValueOf(32), 1);
                    pImage->SetProperty(UI_PROPERTY_BORDER_LEFT, ValueOf(10), 1);
                    pSlot->SetProperty((Property)(unsigned short)g_idMenuEnchantment_SoulGem, (int)pObject, 8);
                    pSlot->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Item, (int)pData, 8);
                    pSlot->SetProperty(UI_PROPERTY_HELP, (int)UI_EnchantmentItemEvent, 0x20);
                    pTile->m_pElement = 0;

                    Element* pCharge = pMenu->Get58(g_idMenuEnchantment_EnchantmentCharge);
                    int iCharge = PrepareCharge(pCharge, pcBuffer, pObject);
                    Element* pName = pMenu->Get58(g_idMenuEnchantment_SpellName);
                    if (pName) UI_SetTextWithCursor(pName, pObject->GetName());
                    SetElementText(pCharge, pcBuffer, kAllocator);
                    pCharge->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Effect, ValueOf(iCharge), 1);
                    delete pCursor;
                } else {
                    ShowMessage(0x21C);
                }
            } else {
                InventoryTile* pTile = 0;
                Element* pItem = pMenu->Get58(g_idMenuEnchantment_Item);
                if (pItem == pSource) {
                    BaseObject* pObject = (BaseObject*)GetPointer(pItem, g_idMenuEnchantment_SoulGem);
                    // This lookup reads the whole four-byte key at the item ID.
                    ItemData* pData = (ItemData*)GetPointer(pItem, *(PropertyKey*)&g_idMenuEnchantment_Item);
                    InventoryData* pInventory = Inventory();
                    pTile = pInventory->FindTileForItem(pObject, pData, TILE_TYPE_INVENTORY);
                    pItem->DestroyChildren();
                    ClearField(pItem, g_idMenuEnchantment_SoulGem);
                    ClearField(pItem, g_idMenuEnchantment_Item);
                    ClearItemCharge(pMenu);
                }
                Element* pGem = pMenu->Get58(g_idMenuEnchantment_SoulGem);
                if (pGem == pSource) {
                    pGem->DestroyChildren();
                    ClearField(pGem, g_idMenuEnchantment_SoulGem);
                    ClearField(pGem, g_idMenuEnchantment_Item);
                    Element* pCharge = ClearGemCharge(pMenu);
                    ResetGemText(pCharge, kAllocator);
                }
                if (pTile) {
                    RestoreTile(pTile);
                    UI_InventoryAddTile(1, pTile);
                }
            }
        }
    finish:
        pMenu->PerformLayout(1);
        UI_EnchantCastTypeClick(iA, iB, iC, iD, (int)pSource);
    }
    return true;
}
