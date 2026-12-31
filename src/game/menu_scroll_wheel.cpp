// Mouse-wheel / arrow step on a scroll pane: finds the pane part, then forwards the step
// to the vertical bar (negative) or the horizontal bar (positive).
#include <game/ui.h>

extern UI_ID g_idPartScrollPane;                 // 0x007d8134
extern UI_ID g_idPartScrollPaneHor;                 // 0x007d8214
extern UI_ID g_idPartScrollPaneVert;                 // 0x007d8228
extern UI_ID g_idPartScrollPane_vert_scrollbar;                 // 0x007d81cc
extern UI_ID g_idPartScrollPane_hor_scrollbar;  // 0x007d815c
extern UI_ID g_idPartScrollBar_left_arrow;      // 0x007d80a0
extern UI_ID g_idPartScrollBar_right_arrow;     // 0x007d8066

void UI_UpdateScrollBar(Element* pBar, int iEvent, int iA, int iB, Element* pArrow);   // 0x00647a60

bool UI_ScrollStepEvent(Element* pElement, int iEvent, int iA, int iB) {
    Element* pRoot = pElement->GetTopLevelParent();
    Element* pPart = pElement->FindPartRootOrComponent(g_idPartScrollPane);
    if (!pPart || pPart == pRoot) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneVert);
    if (!pPart || pPart == pRoot) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneHor);
    Element* pBar = pPart->FindChild(g_idPartScrollPane_vert_scrollbar);
    if (!pBar) {
        pBar = pPart->FindChild(g_idPartScrollPane_hor_scrollbar);
        if (!pBar) return true;
    }
    Element* pLeft = pPart->FindChild(g_idPartScrollBar_left_arrow);
    Element* pRight = pPart->FindChild(g_idPartScrollBar_right_arrow);
    if (iA < 0) {
        UI_UpdateScrollBar(pBar, UI_PROPERTY_SCROLL_DOWN, iA, iB, pRight);
        return true;
    }
    if (iA > 0) UI_UpdateScrollBar(pBar, UI_PROPERTY_SCROLL_UP, iA, iB, pLeft);
    return true;
}
