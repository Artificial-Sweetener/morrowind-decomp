// The width and height of an element that may take them from its parent, for the menus.
// The same as Element::GetResolvedWidth and GetResolvedHeight, expanded for the element
// itself and called for its parent. ui_element_layout.h has the forms for ui_element_*.cpp.
#ifndef GAME_UI_ELEMENT_DIMENSIONS_H
#define GAME_UI_ELEMENT_DIMENSIONS_H

#include <stdlib.h>
#include <game/ui.h>

static inline int UI_GetWidth(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int UI_GetHeight(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

#endif // GAME_UI_ELEMENT_DIMENSIONS_H
