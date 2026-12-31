// Scroll pane lookups: the pane part (vertical, then horizontal, then the plain one) and
// one of its children.
#include <game/ui.h>

extern UI_ID g_idPartScrollPane;                 // 0x007d8134
extern UI_ID g_idPartScrollPaneHor;                 // 0x007d8214
extern UI_ID g_idPartScrollPaneVert;                 // 0x007d8228
extern UI_ID g_idPartScrollPane_vert_scrollbar;                 // 0x007d81cc
extern UI_ID g_idPartScrollPane_hor_layout;                 // 0x007d8208

Element* UI_ScrollGetVertScrollbar(Element* pElement) {
    Element* pPart = pElement->FindPartRootOrComponent(g_idPartScrollPane);
    if (!pPart) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneHor);
    if (!pPart) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneVert);
    return pPart->FindChild(g_idPartScrollPane_vert_scrollbar);
}

Element* UI_ScrollGetHorLayout(Element* pElement) {
    Element* pPart = pElement->FindPartRootOrComponent(g_idPartScrollPane);
    if (!pPart) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneHor);
    if (!pPart) pPart = pElement->FindPartRootOrComponent(g_idPartScrollPaneVert);
    return pPart->FindChild(g_idPartScrollPane_hor_layout);
}
