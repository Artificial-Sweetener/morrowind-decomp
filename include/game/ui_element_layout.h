// Inline helpers for laying out UI elements: what the game expands where an
// element's own size or limits are read. The functions with the same purpose in
// ui.h (GetResolvedWidth and so on) are the out-of-line copies.
#ifndef GAME_UI_ELEMENT_LAYOUT_H
#define GAME_UI_ELEMENT_LAYOUT_H

#include <stdlib.h>
#include <game/ui.h>

// The box of an element's scene node, relative to the element (MWSE nodeMinX to
// nodeMaxY). ui.h still has it as m_pad09C.
struct ElementNodeBox {
    int m_iMinX;   // +0x9C
    int m_iMaxX;   // +0xA0
    int m_iMinY;   // +0xA4
    int m_iMaxY;   // +0xA8
};

static inline const ElementNodeBox& GetNodeBox(const Element* pElement) {
    return *(const ElementNodeBox*)pElement->m_pad09C;
}

// The members the game expands in place where an element reads its own size and
// limits; ui_element_inherited.cpp and ui_element_limits.cpp have the copies that
// are called. Heights are positive while the y axis points up, so an element
// reaches from its y down to y minus its height.
inline int Element::GetResolvedWidth() {
    return (m_pParent && m_iWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetResolvedWidth() : abs(m_iWidth);
}

inline int Element::GetResolvedHeight() {
    return (m_pParent && m_iHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetResolvedHeight() : abs(m_iHeight);
}

inline int Element::GetMinWidth() {
    return (m_pParent && m_iMinWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMinWidth() : m_iMinWidth;
}

inline int Element::GetMinHeight() {
    return (m_pParent && m_iMinHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMinHeight() : m_iMinHeight;
}

// Without a limit this is a very large number.
inline int Element::GetMaxWidth() {
    return (m_pParent && m_iMaxWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMaxWidth()
        : (m_iMaxWidth >= 0 ? m_iMaxWidth : 0x3FFFFFFF);
}

inline int Element::GetMaxHeight() {
    return (m_pParent && m_iMaxHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMaxHeight()
        : (m_iMaxHeight >= 0 ? m_iMaxHeight : 0x3FFFFFFF);
}

inline void Element::SetPositionX(int iValue) {
    if (m_iPositionX != iValue) m_bFlagPosChanged = true;
    m_iCachedOffsetX += iValue - m_iPositionX;
    m_iPositionX = iValue;
}

inline void Element::SetPositionY(int iValue) {
    if (m_iPositionY != iValue) m_bFlagPosChanged = true;
    m_iCachedOffsetY += iValue - m_iPositionY;
    m_iPositionY = iValue;
}

// Each side's padding, or else the padding for all sides.
static inline int PaddingLeft(const Element* pElement) {
    return pElement->m_iPaddingLeft > 0 ? pElement->m_iPaddingLeft : pElement->m_iPaddingAllSides;
}

static inline int PaddingRight(const Element* pElement) {
    return pElement->m_iPaddingRight > 0 ? pElement->m_iPaddingRight : pElement->m_iPaddingAllSides;
}

static inline int PaddingBottom(const Element* pElement) {
    return pElement->m_iPaddingBottom > 0 ? pElement->m_iPaddingBottom : pElement->m_iPaddingAllSides;
}

static inline int PaddingTop(const Element* pElement) {
    return pElement->m_iPaddingTop > 0 ? pElement->m_iPaddingTop : pElement->m_iPaddingAllSides;
}

// The menu an element belongs to: the topmost one below the main or help root.
static inline Element* TopLevelParent(Element* pElement) {
    Element* p = pElement;
    while (p && p->m_pParent && p->m_pParent != g_pUIMainRoot && p->m_pParent != g_pUIHelpRoot) p = p->m_pParent;
    return p;
}

// The type of a property an element has itself; 0 if it does not have it.
static inline char PropertyTypeOf(Element* pElement, Property eProperty) {
    char cType = 0;
    std::map<Property, PropertyEntry>::iterator it = pElement->m_mapProperties.find(eProperty);
    if (it != pElement->m_mapProperties.end()) cType = it->second.m_ucType & 0x7F;
    return cType;
}

typedef void (__cdecl *ElementHandler)(Element* pElement, UI_ID idEvent, int iValue, unsigned char ucType);

// Properties up to this id have no handler that is told of a new value.
const UI_ID LAST_QUIET_PROPERTY = (UI_ID)0x8108;

// What the game expands in SetProperty; ui_element_siblings.cpp has the copy
// that is called.
inline void Element::CallPostSetHandler(UI_ID idEvent, int iValue, unsigned char ucType) {
    if (idEvent > LAST_QUIET_PROPERTY) {
        ElementHandler pfnHandler = (ElementHandler)GetProperty(UI_PROPERTY_POST_PROCESS_SET, 0x40, 0, 0).m_pPointer;
        if (pfnHandler) pfnHandler(this, idEvent, iValue, ucType);
    }
}

#endif // GAME_UI_ELEMENT_LAYOUT_H
