// The properties of a UI element: values kept by id in a map, each with its type.
#include <game/ui_element_layout.h>

extern bool g_bUnknown7B2CB5;   // 0x007b2cb5
std::string __cdecl UI_GetIDNameString(UI_ID id);   // 0x0057b120: working name

// While g_bUnknown7B2CB5 is set, the type gets a mark of its own.
const unsigned char PROPERTY_TYPE_MARK = 0x80;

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
//
// NOT MATCHING YET (0x00582b80): 177 bytes of 140. The original calls map::find
// (0x00589180) in the first loop, where PropertyTypeOf expands it here.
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
        if (p->GetProperty(UI_PROPERTY_IS_PART, 0x10, 0, 0).m_eProperty == id) return p;
        p = p->m_pParent;
    }
    return FindChildByTag58(id);
}

// The element's text; with UI_PROPERTY_TEXT_INHERIT set, the first text there is
// going up from it. GetFilename does the same for the file name.
//
// NOT MATCHING YET (0x00580c50): in the original both copies of the text call
// assign() from inside the expanded copy constructor; here the last one expands
// assign() as well. Another inline call after it would settle that, but nothing
// shows which. Tried: helpers of one and two levels around each return, a shared
// return, and the text by reference.
std::string Element::GetTextString() {   // 0x00580c50
    Element* p = this;
    if (GetProperty(UI_PROPERTY_TEXT_INHERIT, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
        for (; p && p != g_pUIMainRoot && p != g_pUIHelpRoot; p = p->m_pParent) {
            if (p->m_strRawText != g_acEmptyText) return p->m_strRawText;
        }
        return g_pUIMainRoot->m_strRawText;
    }
    return m_strRawText;
}

extern UI_ID g_idNextUnnamed;   // 0x007b2cb6: working name; counts down

// SetProperty with the type as a byte, as AllocateChild has it expanded.
static inline void SetPropertyOfType(Element* pElement, Property eProperty, int iValue, unsigned char ucType) {
    if (pElement->CallPreSetHandler(eProperty, iValue, &ucType)) pElement->SetPropertyRaw(eProperty, iValue, ucType);
    pElement->CallPostSetHandler(eProperty, iValue, ucType);
}

// A new element has an id of its own until it is given one.
Element* Element::AllocateChild() {   // 0x0057b390
    Element* pElement = new Element;
    pElement->Reinitialize();
    UI_ID id = g_idNextUnnamed--;
    PropertyValue kID;
    kID.m_eProperty = id;
    SetPropertyOfType(pElement, UI_PROPERTY_ID, kID.m_iInteger, 0x10);
    return pElement;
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
