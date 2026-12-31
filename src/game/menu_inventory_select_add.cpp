// Adds one item's button to the inventory select menu.
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/asset_files.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern char g_szIconPathFormat[];               // 0x00775a78
extern char g_szIconsDir[];                     // 0x00775a80
extern char g_szDefaultIconFormat[];            // 0x00775a64

extern UI_ID g_idPartHelpMenu_brick;                    // 0x007d7c60
extern UI_ID g_idMenuInventorySelect_object;            // 0x007d3b7a
extern UI_ID g_idMenuInventorySelect_extra;             // 0x007d3c48
extern UI_ID g_idMenuInventorySelect_count;             // 0x007d3bce
extern UI_ID g_idMenuInventorySelect_equipped;          // 0x007d3b78
extern UI_ID g_idMenuInventorySelect_shadow_brick;      // 0x007d3c94
extern UI_ID g_idMenuInventorySelect_icon_brick;        // 0x007d3bc0

bool UI_InventorySelectClicked(Element* pTarget, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005d38a0: working name
void UI_InventorySelectEvent();                          // 0x005d4b00: working name

static inline void SetValue(Element* pElement, Property eProperty, int iValue, int iType) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    pElement->SetProperty(eProperty, kValue, iType);
}

static inline void SetWord(Element* pElement, Property eProperty, UI_ID id) {
    PropertyValue kValue;
    *(UI_ID*)&kValue = id;
    pElement->SetProperty(eProperty, kValue, 0x10);
}

void UI_AddInventoryChoice(Element* pPane, BaseObject* pObject, ItemData* pData, int iCount) {   // 0x005d46b0
    if (!pObject) return;
    Property eEquipped = (Property)0xFFFF80BE;
    Property eMagic = (Property)0xFFFF80BE;
    Actor* pPlayer = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
    if (pPlayer->GetEquippedItemExact(pObject, pData))
        eEquipped = (Property)0xFFFF80BD;
    if (pObject->GetEnchantment()) eMagic = (Property)0xFFFF80BD;

    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char cEmpty = 0;
    pObject->GetIconPath();
    if (strlen(pObject->GetIconPath()) == 0) cEmpty = 1;
    sprintf(pcPath, g_szIconPathFormat, g_szIconsDir, pObject->GetIconPath());
    if (!ResolveAssetPath(pcPath, 0) || cEmpty) sprintf(pcPath, g_szDefaultIconFormat, g_szIconsDir);

    Element* pTile = pPane->CreateImage(g_idPartHelpMenu_brick, "Textures\\menu_icon_none.tga", false);
    SetWord(pTile, (Property)0xFFFF8058, g_idPartHelpMenu_brick);
    pTile->SetWidth(48);
    pTile->SetHeight(48);
    pTile->m_iBorderAllSides = 0;
    SetValue(pTile, (Property)0xFFFF8035, (int)UI_InventorySelectClicked, 0x20);
    SetValue(pTile, (Property)0xFFFF8063, (int)UI_InventorySelectEvent, 0x20);
    SetValue(pTile, (Property)g_idMenuInventorySelect_object, (int)pObject, 8);
    SetValue(pTile, (Property)g_idMenuInventorySelect_extra, (int)pData, 8);
    SetValue(pTile, (Property)g_idMenuInventorySelect_count, iCount, 1);
    SetWord(pTile, (Property)g_idMenuInventorySelect_equipped, (UI_ID)eEquipped);
    pTile->m_bFlagExtendImageToBounds = false;

    Element* pShadow = pTile->CreateImage(g_idMenuInventorySelect_shadow_brick, pcPath, false);
    pShadow->SetWidth(32);
    pShadow->SetHeight(32);
    SetValue(pShadow, (Property)0xFFFF8064, 0xFFFF8064, 0x10);
    SetValue(pShadow, (Property)0xFFFF806A, 12, 1);
    SetValue(pShadow, (Property)0xFFFF806B, -12, 1);
    pShadow->SetColour(0, 0, 0, 0.5f);
    pShadow->m_bFlagConsumeMouseEvents = false;
    pShadow->m_fAbsolutePositionAlignX = 0.0f;
    pShadow->m_fAbsolutePositionAlignY = 0.0f;
    pShadow->m_bFlagExtendImageToBounds = true;

    Element* pIcon = pTile->CreateImage(g_idMenuInventorySelect_icon_brick, pcPath, false);
    pIcon->SetWidth(32);
    pIcon->SetHeight(32);
    pIcon->m_iBorderAllSides = 8;
    pIcon->m_bFlagConsumeMouseEvents = false;

    if (eMagic == (Property)0xFFFF80BD) {
        if (eEquipped == (Property)0xFFFF80BD) pTile->SetIcon("Textures\\menu_icon_magic_equip.tga");
        else pTile->SetIcon("Textures\\menu_icon_magic.tga");
    } else if (eEquipped == (Property)0xFFFF80BD) {
        pTile->SetIcon("Textures\\menu_icon_equip.tga");
    }
}
