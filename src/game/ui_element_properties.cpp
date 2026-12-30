// The properties of a UI element: values kept by id in a map, each with its type.
#include <game/ui_element_layout.h>

extern bool g_bUnknown7B2CB5;   // 0x007b2cb5
std::string __cdecl UI_GetIDNameString(UI_ID id);   // 0x0057b120: working name

void Element::SetPropertyRaw(UI_ID id, int iValue, unsigned char ucType) {   // 0x005829c0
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

// The handler asked first may forbid the change or alter the type.
void Element::SetProperty(Property eProperty, int iValue, int iType) {   // 0x00581f30
    if (CallPreSetHandler(eProperty, iValue, (unsigned char*)&iType)) SetPropertyRaw(eProperty, iValue, (unsigned char)iType);
    CallPostSetHandler(eProperty, iValue, (unsigned char)iType);
}

// Going up from this element, the first one that is a part (or, with an id, that
// part); if there is none, the part with that id below this element.
Element* Element::FindPartRootOrComponent(UI_ID id) {   // 0x00582b80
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

// The element's text; with UI_PROPERTY_TEXT_INHERIT set, the first text there is
// going up from it. The return at the end is never reached, but VC6 expands the
// string copies less for it, as in the original.
std::string Element::GetTextString() {   // 0x00580c50
    if (GetProperty(UI_PROPERTY_TEXT_INHERIT, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
        for (Element* p = this; p && p != g_pUIMainRoot && p != g_pUIHelpRoot; p = p->m_pParent) {
            if (p->m_strRawText != g_acEmptyText) return p->m_strRawText;
        }
        return g_pUIMainRoot->m_strRawText;
    } else {
        return m_strRawText;
    }
    return "";
}

// The same for the file name, with UI_PROPERTY_FILENAME_INHERIT.
std::string Element::GetFilenameString() {   // 0x00581060
    if (GetProperty(UI_PROPERTY_FILENAME_INHERIT, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
        for (Element* p = this; p && p != g_pUIMainRoot && p != g_pUIHelpRoot; p = p->m_pParent) {
            if (p->m_strFilename != g_acEmptyText) return p->m_strFilename;
        }
        return g_pUIMainRoot->m_strFilename;
    } else {
        return m_strFilename;
    }
    return "";
}

extern UI_ID g_idNextUnnamed;   // 0x007b2cb6: working name; counts down

// A new element has an id of its own until it is given one.
Element* Element::AllocateChild() {   // 0x0057b390
    Element* pElement = new Element;
    pElement->Reinitialize();
    SetPropertyValue(pElement, UI_PROPERTY_ID, IDValue(g_idNextUnnamed--), 0x10);
    return pElement;
}

// VC6 lays out the end of the first function in a file that takes a string apart
// differently, so these three have to come after AllocateChild.

void Element::SetTextString(std::string strText) {   // 0x00580d20
    if (m_strRawText != strText) {
        if (m_iContentType == UI_PROPERTY_TEXT) m_bFlagContentChanged = true;
        else UpdateInheritedText(strText);
    }
    m_strRawText = strText;
}

// Stops at the first child that has a text itself.
void Element::UpdateInheritedText(std::string strText) {   // 0x00580ea0
    for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); pp++) {
        if ((*pp)->m_strRawText != g_acEmptyText) return;
        if ((*pp)->m_iContentType == UI_PROPERTY_TEXT
            && (*pp)->GetProperty(UI_PROPERTY_TEXT_INHERIT, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) (*pp)->m_bFlagContentChanged = true;
        (*pp)->UpdateInheritedText(strText);
    }
}

void Element::SetFilename(std::string strPath) {   // 0x0058af10
    if (m_strFilename.size() == 0 || m_strFilename != strPath) m_bFlagContentChanged = true;
    m_strFilename = strPath;
}

// Sets the id and the name that goes with it.
//
// NOT MATCHING YET (0x00589680): 386 bytes of 310. The original expands less of
// string::assign, as if one more inline call came after it. With an empty one
// there the size is 309, and only _Eos is called instead of expanded. Tried:
// assign() in all its forms, setters of one and two levels, and a structure for
// the id and the name with its own assignment.
void Element::SetMenuID(UI_ID id) {   // 0x00589680
    *(int*)&m_id = id;
    *(std::string*)m_aName = UI_GetIDNameString(id);
}
