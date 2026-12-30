// Size the HUD and measure its main panel with and without the bottom row.
#include <stdlib.h>
#include <game/global_variable.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_last_menu;
extern UI_ID g_idMenuMulti_magic_icons_layout;
extern UI_ID g_idMenuMulti_max_row_size;
extern UI_ID g_idMenuMulti_main;
extern UI_ID g_idMenuMulti_bottom_row;
extern UI_ID g_idMenuMulti_fillbars_layout;
extern UI_ID g_idMenuMulti_weapon_layout;
extern UI_ID g_idMenuMulti_magic_icons_box;
extern UI_ID g_idMenuMap_panel;

extern int g_iHudWidth;            // 0x007d4b5c
extern int g_iHudHeight;           // 0x007d4b60
extern int g_iHudX;                // 0x007d4b64
extern int g_iHudY;                // 0x007d4b68
extern int g_iHudCompactWidth;     // 0x007d4b6c
extern int g_iHudCompactHeight;    // 0x007d4b70
extern int g_iHudCompactX;         // 0x007d4b74
extern int g_iHudCompactY;         // 0x007d4b78

void UI_SetUpStatBars(Element* pMenu);

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT)
        return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT)
        return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline int GetLeftPadding(Element* pElement) {
    return pElement->m_iPaddingLeft > 0 ? pElement->m_iPaddingLeft : pElement->m_iPaddingAllSides;
}

static inline int GetRightPadding(Element* pElement) {
    if (pElement->m_iPaddingRight <= 0) return pElement->m_iPaddingAllSides;
    return pElement->m_iPaddingRight;
}

static inline void MoveX(Element* pElement, int iPosition) {
    if (pElement->m_iPositionX != iPosition) pElement->m_bFlagPosChanged = true;
    pElement->m_iCachedOffsetX += iPosition - pElement->m_iPositionX;
    pElement->m_iPositionX = iPosition;
}

static inline void MoveY(Element* pElement, int iPosition) {
    if (pElement->m_iPositionY != iPosition) pElement->m_bFlagPosChanged = true;
    pElement->m_iCachedOffsetY += iPosition - pElement->m_iPositionY;
    pElement->m_iPositionY = iPosition;
}

static inline void SetMaxWidth(Element* pElement, int iSize) {
    if (pElement->m_iMaxWidth != iSize) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iSize;
}

static inline void SetMinWidth(Element* pElement, int iSize) {
    if (pElement->m_iMinWidth != iSize) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMinWidth = iSize;
}

static inline void SetMaxHeight(Element* pElement, int iSize) {
    if (pElement->m_iMaxHeight != iSize) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxHeight = iSize;
}

static inline void SetMinHeight(Element* pElement, int iSize) {
    if (pElement->m_iMinHeight != iSize) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMinHeight = iSize;
}

void UI_LayoutMultiMenu(int iVisible) {   // 0x005f43a0
    if (!g_pWorldController->GetMobilePlayer()) return;
    Element* pHud = UI_FindMenu(g_idMenuMulti);
    if (!pHud) {
        pHud = UI_CreateMenu(g_idMenuMulti);
        UI_SetUpStatBars(pHud);
    }
    pHud->TimingUpdate();
    MoveX(pHud, -(g_pWorldController->m_iViewWidth / 2));
    SetMaxWidth(pHud, g_pWorldController->m_iViewWidth);
    SetMinWidth(pHud, g_pWorldController->m_iViewWidth);
    pHud->SetWidth(g_pWorldController->m_iViewWidth);
    MoveY(pHud, g_pWorldController->m_iViewHeight / 2);
    SetMaxHeight(pHud, g_pWorldController->m_iViewHeight);
    SetMinHeight(pHud, g_pWorldController->m_iViewHeight);
    pHud->SetHeight(g_pWorldController->m_iViewHeight);

    bool bShowAll = false;
    if (g_pWorldController->m_pGvarCharGenState && g_pWorldController->m_pGvarCharGenState->m_fValue < 0.0f)
        bShowAll = true;
    PropertyValue kLastMenu;
    kLastMenu.m_iInteger = -1;
    pHud->SetProperty((unsigned short)g_idMenuMulti_last_menu, kLastMenu, 1);
    pHud->PerformLayout(1);
    pHud->TimingUpdate();
    pHud->PerformLayout(1);

    Element* pIcons = pHud->Get58(g_idMenuMulti_magic_icons_layout);
    int iWidth = GetWidthOf(pIcons);
    int iLeft = GetLeftPadding(pIcons);
    int iRight = GetRightPadding(pIcons);
    int iColumns = (iWidth - iRight - iLeft) / 16;
    PropertyValue kMaxRowSize;
    kMaxRowSize.m_iInteger = iColumns;
    pHud->SetProperty((unsigned short)g_idMenuMulti_max_row_size, kMaxRowSize, 1);

    Element* pMain = pHud->Get58(g_idMenuMulti_main);
    g_iHudWidth = GetWidthOf(pMain);
    g_iHudHeight = GetHeightOf(pMain);
    g_iHudX = pMain->m_iAbsoluteX;
    g_iHudY = pMain->m_iAbsoluteY;

    // Measure the panel again with the bottom row hidden.
    pHud->TimingUpdate();
    Element* pBottom = pHud->Get58(g_idMenuMulti_bottom_row);
    pBottom->SetVisible(false);
    pHud->PerformLayout(1);
    g_iHudCompactWidth = GetWidthOf(pMain);
    g_iHudCompactHeight = GetHeightOf(pMain);
    g_iHudCompactX = pMain->m_iAbsoluteX;
    g_iHudCompactY = pMain->m_iAbsoluteY;
    pBottom = pHud->Get58(g_idMenuMulti_bottom_row);
    pBottom->SetVisible(true);

    Element* pBars = pHud->Get58(g_idMenuMulti_fillbars_layout);
    pBars->SetVisible((char)g_pWorldController->m_pMenuController->IsStatsMenuUsable() || bShowAll);
    Element* pWeapon = pHud->Get58(g_idMenuMulti_weapon_layout);
    pWeapon->SetVisible((char)g_pWorldController->m_pMenuController->IsInventoryMenuUsable() || bShowAll);
    Element* pMagicIcons = pHud->Get58(g_idMenuMulti_magic_icons_box);
    pMagicIcons->SetVisible((char)g_pWorldController->m_pMenuController->IsMagicMenuUsable() || bShowAll);
    Element* pMagic = pHud->Get58(g_idMenuMulti_magic_layout);
    pMagic->SetVisible((char)g_pWorldController->m_pMenuController->IsMagicMenuUsable() || bShowAll);
    Element* pMap = pHud->Get58(g_idMenuMap_panel);
    pMap->SetVisible((char)g_pWorldController->m_pMenuController->IsMapMenuUsable() || bShowAll);
    pHud->SetFlag57F2(iVisible);
    pHud->TimingUpdate();
    pHud->PerformLayout(1);
}
