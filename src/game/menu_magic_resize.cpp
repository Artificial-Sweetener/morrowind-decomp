// Keeping the magic menu at its width and height limits. Function names are
// working names.
#include <stdlib.h>
#include <game/menu_frame_calls.h>
#include <game/ui.h>
#include <game/ui_element_dimensions.h>
#include <game/world_controller.h>


static inline int GetMinWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iMinWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetMinWidth();
    return pElement->m_iMinWidth;
}
static inline int GetMinHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iMinHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetMinHeight();
    return pElement->m_iMinHeight;
}

bool UI_MagicMenuLimitSize(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005e2ca0
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    bool bNarrow = UI_GetWidth(pMenu) == GetMinWidthOf(pMenu);
    bool bShort = UI_GetHeight(pMenu) == GetMinHeightOf(pMenu);
    if (bNarrow) pMenu->SetWidth(GetMinWidthOf(pMenu));
    if (bShort) {
        pMenu->SetHeight(GetMinHeightOf(pMenu));
        pMenu->RequestRelayout();
    }
    pMenu->PerformLayout(1);
    FrameCall kCall;
    kCall.m_pElement = pMenu;
    kCall.m_pfnHandler = UI_MagicMenuLimitSize;
    g_pWorldController->m_pMenuController->m_pMenuInputController->RemoveFrameCall(kCall);
    return true;
}
