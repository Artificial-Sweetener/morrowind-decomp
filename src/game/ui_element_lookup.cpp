// Looking up a property of a UI element: its own, or one it inherits.
#include <game/debug.h>
#include <game/ui.h>

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

// The value of a property: the member that holds it, or the entry in the map, or
// what the parents have if it is inherited.
PropertyValue Element::GetProperty(Property eProperty, unsigned char ucType, Element* pSource, bool bInherit) {   // 0x00581440
    if (!this) return ValueOf(UI_PROPERTY_NULL);
    if (m_cTag == 'x') return ValueOf(UI_PROPERTY_NULL);
    if (m_cTag != 'X') ReportError("Menu Error: Memory pointer corrupted.");
    PropertyValue kValue;
    kValue.m_iInteger = 0;
    ucType &= 0x7F;
    Element* pOwner = pSource;
    if (pSource == this) bInherit = true;
    else if (!pSource) pOwner = this;
    if (GetMemberProperty(eProperty, ucType, pSource, &kValue)) {
        if (kValue.m_eProperty != UI_PROPERTY_INHERIT) return kValue;
        Element* p = m_pParent;
        while (p && kValue.m_eProperty == UI_PROPERTY_INHERIT) {
            p->GetMemberProperty(eProperty, ucType, p, &kValue);
            p = p->m_pParent;
        }
        if (p) return kValue;
    }
    if (pOwner->m_mapProperties.size() != 0) {
        std::map<Property, PropertyEntry>::iterator it = pOwner->m_mapProperties.find(eProperty);
        if (it == pOwner->m_mapProperties.end()) {
            // One side of the border or the padding: ask for all sides.
            Property eAllSides = eProperty;
            switch (eProperty) {
            case UI_PROPERTY_BORDER_TOP:
            case UI_PROPERTY_BORDER_LEFT:
            case UI_PROPERTY_BORDER_BOTTOM:
            case UI_PROPERTY_BORDER_RIGHT:
                eAllSides = UI_PROPERTY_BORDER;
                break;
            case UI_PROPERTY_PADDING_TOP:
            case UI_PROPERTY_PADDING_BOTTOM:
            case UI_PROPERTY_PADDING_LEFT:
            case UI_PROPERTY_PADDING_RIGHT:
                eAllSides = UI_PROPERTY_PADDING;
                break;
            }
            if (eAllSides != eProperty) return GetProperty(eAllSides, ucType, pSource, false);
            if (bInherit) {
                if (m_pParent) return m_pParent->GetProperty(eProperty, ucType, m_pParent, bInherit);
                return kValue;
            }
            return kValue;
        }
        PropertyEntry kEntry = it->second;
        PropertyValue kFound = kEntry.m_kValue;
        kValue.m_iInteger = 0;
        unsigned char ucFound = kEntry.m_ucType & 0x7F;
        if (ucType == ucFound) {
            kValue = kFound;
        } else if (kFound.m_eProperty == UI_PROPERTY_INHERIT && ucFound == 0x10 && m_pParent) {
            kValue = m_pParent->GetProperty(eProperty, ucType, m_pParent, bInherit);
        }
        return kValue;
    }
    return ValueOf(0);
}
