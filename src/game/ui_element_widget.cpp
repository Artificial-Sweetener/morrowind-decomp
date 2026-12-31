#include <game/tree_map.h>
// Creating a UI element of a widget class, such as a button or a scroll bar.
#include <windows.h>
#include <game/ui_element_part.h>

typedef void (__cdecl *WidgetInitializer)(Element* pElement);

extern bool g_bUnknown7B2CB5;   // 0x007b2cb5

// Expanded here; ui_element_properties.cpp has the copy that is called.
inline void Element::SetPropertyRaw(UI_ID id, int iValue, unsigned char ucType) {
    if (g_bUnknown7B2CB5) ucType |= PROPERTY_TYPE_MARK;
    else ucType &= ~PROPERTY_TYPE_MARK;
    std::map<Property, PropertyEntry>::iterator it = m_mapProperties.find(id);
    if (it == m_mapProperties.end()) {
        PropertyEntry kEntry;
        kEntry.m_kValue.m_iInteger = iValue;
        kEntry.m_ucType = ucType;
        m_mapProperties.insert(std::map<Property, PropertyEntry>::value_type(id, kEntry));
    } else {
        it->second.m_kValue.m_iInteger = iValue;
        it->second.m_ucType = ucType;
    }
}

// Whether pChild is among pParent's children.
static inline bool HasChild(Element* pParent, Element* pChild) {
    for (Element** pp = pParent->m_vChildren.begin(); pp != pParent->m_vChildren.end();) {
        if (*pp++ == pChild) return true;
    }
    return false;
}

// The new element replaces this one or becomes its last child.
Element* Element::CreateWidget(UI_ID id, WidgetInitializer pfnInitialize, bool bReplace) {   // 0x00588140
    if (m_cTag != 'X') return 0;
    Element* pElement;
    if (bReplace) {
        pElement = this;
        bool bStamped = m_iUpdateReqTimestamp != 0;
        Element* pParent = m_pParent;
        ReleaseContents(1);
        Reinitialize();
        m_pParent = pParent;
        if (!HasChild(pParent, this)) pParent->AttachChild(this, 0);
        if (bStamped) m_iUpdateReqTimestamp = GetTickCount();
    } else {
        Element* pChild = AllocateChild();
        AttachChild(pChild, 0);
        pChild->m_iUpdateReqTimestamp = GetTickCount();
        pElement = pChild;
    }
    // The part this element belongs to, or else its menu, gets a property with the
    // new element, so that it can be found by the id.
    if (id < UI_PROPERTY_NULL || id > UI_ID_HELP_MENU) {
        Element* pOwner = FindPartRootOrComponent(UI_PROPERTY_NULL);
        if (!pOwner) pOwner = TopLevelParent(this);
        SetPropertyValue(pOwner, id, ElementValue(pElement), 8);
    }
    pfnInitialize(pElement);
    pElement->SetMenuID(id);
    return pElement;
}
