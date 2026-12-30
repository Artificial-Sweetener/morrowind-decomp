// Finding the part of a menu that a UI element belongs to, for the functions that
// expand it; ui_element_properties.cpp has the copy that is called.
#ifndef GAME_UI_ELEMENT_PART_H
#define GAME_UI_ELEMENT_PART_H

#include <game/ui_element_layout.h>

inline Element* Element::FindPartRootOrComponent(UI_ID id) {
    Element* p = this;
    if (id == UI_PROPERTY_NULL) {
        while (p) {
            if (PropertyTypeOf(p, UI_PROPERTY_IS_PART)) break;
            p = p->m_pParent;
        }
        return p;
    }
    while (p) {
        if (IsPartWithID(p, id)) return p;
        p = p->m_pParent;
    }
    return FindChildByTag58(id);
}

#endif // GAME_UI_ELEMENT_PART_H
