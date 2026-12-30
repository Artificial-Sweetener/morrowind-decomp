// Rebuild the inventory scroll pane from the tiles that pass its filters.
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/asset_files.h>
#include <game/inventory_data.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_originallocation;
extern UI_ID g_idPartHelpMenu_brick;
extern UI_ID g_idMenuInventory_scrollpane;
extern UI_ID g_idMenuInventory_Object;
extern UI_ID g_idMenuInventory_Thing;
extern UI_ID g_idMenuInventory_extra;
extern UI_ID g_idMenuInventory_count;
extern UI_ID g_idMenuInventory_NumberIcons;

// This caller passes the item data too. The filter reads only the first two arguments.
bool TES3_FilterInventoryTile(InventoryTile* pTile, BaseObject* pItem, ItemData* pData);
bool UI_InventoryOnUpdateDrag(Element* pElement, int iA, int iB, int iC, Element* pSource);
bool UI_InventoryItemHover(int iA, int iB, int iC, int iD, Element* pSource);

struct ElementStringSink {
    void SetTextValue(std::string strText);
    void SetIconValue(std::string strPath);
};

static inline EquipmentStack* GetWeapon(MobilePlayer* pPlayer) {
    EquipmentStack* pWeapon = pPlayer->m_pReadiedWeapon;
    return pWeapon;
}

static inline BaseObject* GetWeaponObject(EquipmentStack* pWeapon) {
    BaseObject* pItem = pWeapon->m_pObject;
    return pItem;
}

static inline void SetInt(Element* p, Property id, int i) {
    PropertyValue value;
    value.m_iInteger = i;
    p->SetProperty(id, value, 1);
}

// The nested setters affect how far VC6 inlines std::string construction.
static inline void SetMenuText(Element* p, const char* pc) {
    ((ElementStringSink*)p)->SetTextValue(pc);
}

static inline void SetWeaponTitle(Element* pMenu, BaseObject* pItem) {
    SetMenuText(pMenu, pItem->GetName());
}

static inline void SetTileIcon(Element* pElement, const char* pcPath) {
    ((ElementStringSink*)pElement)->SetIconValue(pcPath);
}

static inline void SetFrameTexture(Element* p, const char* pc) {
    SetTileIcon(p, pc);
}

static inline void SetInherited(Element* p, Property id) {
    PropertyValue kValue;
    kValue.m_iInteger = UI_PROPERTY_INHERIT;
    p->SetProperty(id, kValue, UI_PROPERTY_TYPE_PROPERTY);
}

static inline void SetBorder(Element* pBorder, InventoryTile* pTile, int iHeight) {
    pBorder->SetMenuAlpha(1.0f);
    PropertyKey kBrick;
    kBrick.m_id = g_idPartHelpMenu_brick;
    pBorder->SetProperty(UI_PROPERTY_IS_PART, *(int*)&kBrick, UI_PROPERTY_TYPE_PROPERTY);
    PropertyValue kObject;
    kObject.m_pPointer = pTile->GetItem();
    pBorder->SetProperty((unsigned short)g_idMenuInventory_Object, kObject, 8);
    PropertyValue kBorder;
    kBorder.m_iInteger = 0;
    pBorder->SetProperty(UI_PROPERTY_BORDER, kBorder, 1);
    PropertyValue kWidth;
    kWidth.m_iInteger = 44;
    pBorder->SetProperty(UI_PROPERTY_WIDTH, kWidth, 1);
    PropertyValue kHeight;
    kHeight.m_iInteger = iHeight;
    pBorder->SetProperty(UI_PROPERTY_HEIGHT, kHeight, 1);
    pBorder->SetProperty(UI_PROPERTY_CLICK, (int)UI_InventoryOnUpdateDrag, 0x20);
    pBorder->SetProperty(UI_PROPERTY_HELP, (int)UI_InventoryItemHover, 0x20);
    pBorder->SetProperty((unsigned short)g_idMenuInventory_Thing, (int)pTile, 8);
    PropertyValue kExtra;
    kExtra.m_pPointer = pTile->GetItemData();
    pBorder->SetProperty((unsigned short)g_idMenuInventory_extra, kExtra, 8);
    pBorder->m_bFlagExtendImageToBounds = false;
    pTile->SetElement(pBorder);
}

static inline void SetShadow(Element* pShadow) {
    PropertyValue kScale;
    kScale.m_iInteger = UI_PROPERTY_SCALE;
    pShadow->SetProperty(UI_PROPERTY_SCALE, kScale, UI_PROPERTY_TYPE_PROPERTY);
    PropertyValue kWidth;
    kWidth.m_iInteger = 32;
    pShadow->SetProperty(UI_PROPERTY_WIDTH, kWidth, 1);
    PropertyValue kHeight;
    kHeight.m_iInteger = 32;
    pShadow->SetProperty(UI_PROPERTY_HEIGHT, kHeight, 1);
    // A fresh value per property keeps VC6 from reusing a single register.
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pShadow->SetProperty(UI_PROPERTY_CLICK, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pShadow->SetProperty((unsigned short)g_idMenuInventory_Thing, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pShadow->SetProperty((unsigned short)g_idMenuInventory_extra, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pShadow->SetProperty((unsigned short)g_idMenuInventory_Object, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pShadow->SetProperty((unsigned short)g_idMenuInventory_count, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    pShadow->m_fAbsolutePositionAlignX = 0.0f;
    pShadow->m_fAbsolutePositionAlignY = 0.0f;
    PropertyValue kOffsetX;
    kOffsetX.m_iInteger = 10;
    pShadow->SetProperty(UI_PROPERTY_NODE_OFFSET_X, kOffsetX, 1);
    PropertyValue kOffsetY;
    kOffsetY.m_iInteger = -10;
    pShadow->SetProperty(UI_PROPERTY_NODE_OFFSET_Y, kOffsetY, 1);
    pShadow->SetColour(0, 0, 0, -1.0f);
    pShadow->SetMenuAlpha(0.5f);
    pShadow->m_bFlagExtendImageToBounds = false;
}

// Equipment, enchantment and barter each select a bit in the frame style.
static inline int GetStyle(InventoryTile* pTile) {
    int iStyle = 0;
    if (pTile->GetFlags() == TILE_FLAGS_EQUIPPED || pTile->GetFlags() == TILE_FLAGS_EQUIPPED + 1)
        iStyle = 1;
    if (pTile->GetItem() && pTile->GetItem()->GetEnchantment()) iStyle += 2;
    if (pTile->GetFlags() == TILE_FLAGS_BARTERED) iStyle += 4;
    return iStyle;
}

static inline void SetCount(Element* pCount, const char* pcBuffer) {
    ((ElementStringSink*)pCount)->SetTextValue(pcBuffer);
    pCount->m_fAbsolutePositionAlignX = 1.0f;
    pCount->m_fAbsolutePositionAlignY = 1.0f;
    SetInherited(pCount, UI_PROPERTY_CLICK);
    SetInherited(pCount, (unsigned short)g_idMenuInventory_Thing);
    SetInherited(pCount, (unsigned short)g_idMenuInventory_extra);
    // These last setters exceed the inlining budget if called through SetInherited.
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pCount->SetProperty((unsigned short)g_idMenuInventory_Object, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
    {
        PropertyValue kValue;
        kValue.m_iInteger = UI_PROPERTY_INHERIT;
        pCount->SetProperty((unsigned short)g_idMenuInventory_count, kValue, UI_PROPERTY_TYPE_PROPERTY);
    }
}

void UI_UpdateInventoryTiles() {
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (!pMenu) return;

    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    bool bBusy = pMenu->m_iUpdateReqTimestamp != 0;
    Element* pCursor = UI_FindHelpLayerMenu(UI_ID_CURSOR_ICON);
    InventoryTile* pDragged = 0;
    PropertyKey kOrigin;
    if (pCursor) {
        kOrigin.m_id = g_idPartHelpMenu_originallocation;
        pDragged = (InventoryTile*)pCursor->GetProperty(*(int*)&kOrigin, 8, 0, 0).m_pPointer;
    }
    pMenu->TimingUpdate();
    if (GetWeapon(g_pWorldController->GetMobilePlayer())
        && GetWeapon(g_pWorldController->GetMobilePlayer())->m_pObject) {
        EquipmentStack* pWeapon = GetWeapon(g_pWorldController->GetMobilePlayer());
        SetWeaponTitle(pMenu, GetWeaponObject(pWeapon));
    }

    Element* pContent = WidgetScrollPane_GetContentPane(pMenu->Get58(g_idMenuInventory_scrollpane));
    pContent->SetProperty(UI_PROPERTY_CLICK, (int)UI_InventoryOnUpdateDrag, 0x20);
    Element* pFrame = UI_GetScrollPaneFrame(pMenu->Get58(g_idMenuInventory_scrollpane));
    pFrame->SetProperty(UI_PROPERTY_CLICK, (int)UI_InventoryOnUpdateDrag, 0x20);
    pContent->DestroyChildren();

    InventoryData* pInventory = g_pWorldController->m_pInventoryData;
    InventoryTile** ppEnd = pInventory->m_vecTiles.end();
    InventoryTile** ppTile = pInventory->m_vecTiles.begin();
    IteratedList* pVisible = new IteratedList;
    for (; ppTile != ppEnd; ++ppTile) {
        InventoryTile* pTile = *ppTile;
        if (pTile != pDragged && pTile->m_iTileType == TILE_TYPE_INVENTORY) {
            if (TES3_FilterInventoryTile(pTile, pTile->GetItem(), pTile->GetItemData()))
                pVisible->AddTail(pTile);
            else
                pTile->SetElement(0);
        }
    }

    Element* pColumn = pContent->CreateBlock(UI_PROPERTY_NULL, false);
    pColumn->SetAutoWidth(true);
    pColumn->SetAutoHeight(true);
    PropertyValue kFlow;
    kFlow.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pColumn->SetProperty(UI_PROPERTY_FLOW, kFlow, UI_PROPERTY_TYPE_PROPERTY);
    int iCount = pVisible->GetCount();
    IteratedList::Node* pNode = pVisible->GetFirst();
    if (iCount > 0) {
        int iHeight = 44;
        int iRemaining = iCount;
        for (; iRemaining; --iRemaining) {
            InventoryTile* pTile = (InventoryTile*)pNode->GetData();
            BaseObject* pItem = pTile->GetItem();
            bool bEmpty = false;
            // The original queries the path once before checking its length.
            pItem->GetIconPath();
            if (!strlen(pItem->GetIconPath())) bEmpty = true;
            // Both calls return the same scratch buffer for this thread.
            char* pcIcon = g_kThreadSafeStringBuffer.Get();
            sprintf(pcIcon, "%s\\%s", "Icons", pItem->GetIconPath());
            if (!ResolveAssetPath(pcIcon, 0) || bEmpty)
                sprintf(pcIcon, "%s\\Default Icon.tga", "Icons");

            Element* pBorder = pColumn->CreateImage(UI_PROPERTY_NULL, "Textures\\menu_icon_none.tga", false);
            SetBorder(pBorder, pTile, iHeight);
            Element* pShadow = pBorder->CreateImage(UI_PROPERTY_NULL, pcBuffer, false);
            SetShadow(pShadow);
            Element* pIcon = pBorder->CreateImage(UI_PROPERTY_NULL, pcBuffer, false);
            SetInt(pIcon, UI_PROPERTY_BORDER, 6);
            SetInt(pIcon, UI_PROPERTY_WIDTH, 32);
            SetInt(pIcon, UI_PROPERTY_HEIGHT, 32);
            SetInherited(pIcon, UI_PROPERTY_CLICK);
            SetInherited(pIcon, (unsigned short)g_idMenuInventory_Thing);
            SetInherited(pIcon, (unsigned short)g_idMenuInventory_extra);
            SetInherited(pIcon, (unsigned short)g_idMenuInventory_Object);
            SetInherited(pIcon, (unsigned short)g_idMenuInventory_count);

            int iStyle = GetStyle(pTile);
            if (iStyle == 1) SetFrameTexture(pBorder, "Textures\\menu_icon_equip.tga");
            else if (iStyle == 2) SetFrameTexture(pBorder, "Textures\\menu_icon_magic.tga");
            else if (iStyle == 3) SetFrameTexture(pBorder, "Textures\\menu_icon_magic_equip.tga");
            else if (iStyle == 4) SetFrameTexture(pBorder, "Textures\\menu_icon_barter.tga");
            else if (iStyle == 6) SetFrameTexture(pBorder, "Textures\\menu_icon_magic_barter.tga");
            pBorder->SetMenuAlpha(1.0f);

            int iStack = pTile->GetCount();
            if (iStack > 1) {
                if (iStack > 9999) sprintf(pcBuffer, "%d%s", iStack / 1000, "K");
                else sprintf(pcBuffer, "%d", iStack);
                Element* pCount = pIcon->CreateLabel(g_idMenuInventory_count, pcBuffer, false, false);
                SetCount(pCount, pcBuffer);
                pCount->SetPaletteColour(UI_PROPERTY_COUNT_COLOR);
            }
            pNode = pVisible->GetNext();
        }
    }
    pMenu->SetProperty((unsigned short)g_idMenuInventory_NumberIcons, iCount, 1);
    delete pVisible;
    if (!bBusy) pMenu->PerformLayout(1);
}
