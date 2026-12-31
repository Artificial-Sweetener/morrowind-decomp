// Keeps the inventory menu big enough for the character picture and the weight bar.
#include <stdlib.h>
#include <game/ui.h>

extern UI_ID g_idMenuInventory;              // 0x007d3988
extern UI_ID g_idPartDragMenu_main;          // 0x007d7908
extern UI_ID g_idMenuInventory_Weightbar;    // 0x007d3a64

static inline int GetOuterWidth(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetOuterHeight(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline int SideOf(int iSide, int iAll) {
    if (iSide <= 0) return iAll;
    return iSide;
}
#define SIDE(pElement, side, all) SideOf((pElement)->side, (pElement)->all)

static inline void SetMinSize(Element* pElement, int iWidth, int iHeight) {
    if (pElement->m_iMinWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMinWidth = iWidth;
    if (pElement->m_iMinHeight != iHeight) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMinHeight = iHeight;
}

void UI_UpdateInventoryPaperDoll() {   // 0x005cab40
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    bool bUpdatePending = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    Element* pMain = pMenu->FindChild(g_idPartDragMenu_main);
    Element* pBar = pMenu->FindChild(g_idMenuInventory_Weightbar);

    int iMenuWidth = GetOuterWidth(pMenu);
    int iMainWidth = GetOuterWidth(pMain);
    int iPadLeft = SIDE(pMain, m_iPaddingLeft, m_iPaddingAllSides);
    int iPadRight = SIDE(pMain, m_iPaddingRight, m_iPaddingAllSides);
    int iWidth = iMenuWidth - iMainWidth + iPadLeft + iPadRight;
    int iBarWidth = GetOuterWidth(pBar);
    int iBorderLeft = SIDE(pBar, m_iBorderLeft, m_iBorderAllSides);
    int iBorderRight = SIDE(pBar, m_iBorderRight, m_iBorderAllSides);
    iWidth += iBarWidth + iBorderLeft + iBorderRight;
    int iMenuHeight = GetOuterHeight(pMenu);
    int iMainHeight = GetOuterHeight(pMain);
    int iPadTop = SIDE(pMain, m_iPaddingTop, m_iPaddingAllSides);
    int iPadBottom = SIDE(pMain, m_iPaddingBottom, m_iPaddingAllSides);
    int iHeight = iMenuHeight - iMainHeight + iPadTop + iPadBottom;
    int iBarHeight = GetOuterHeight(pBar);
    int iEdgeBottom = SIDE(pBar, m_iBorderBottom, m_iBorderAllSides);
    int iEdgeTop = SIDE(pBar, m_iBorderTop, m_iBorderAllSides);
    iHeight += iBarHeight + iEdgeBottom + iEdgeTop;

    SetMinSize(pMenu, iWidth, iHeight);
    if (GetOuterWidth(pMenu) < iWidth) pMenu->SetWidth(iWidth);
    if (GetOuterHeight(pMenu) < iHeight) pMenu->SetHeight(iHeight);
    if (!bUpdatePending) pMenu->PerformLayout(true);
}
