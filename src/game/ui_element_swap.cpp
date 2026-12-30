// Exchanging two UI elements.
#include <game/ui.h>

static inline unsigned int GetChildIndex(Element* pParent, Element* pChild) {
    unsigned int i;
    for (i = 0; i < pParent->m_vChildren.size(); i++) {
        if (pParent->m_vChildren[i] == pChild) break;
    }
    return i;
}

// Expanded here; ui_element.cpp has the copy that is called.
inline void Element::ReattachToParent(Element* pParent) {
    m_pParent = pParent;
    for (Element** pp = pParent->m_vChildren.begin(); pp != pParent->m_vChildren.end(); ) {
        if (*pp++ == this) return;
    }
    pParent->AttachChild(this, 0);
}

// The two take each other's place, in the same parent or in two.
void Element::SwapPlaces(Element* pOther) {   // 0x00583340
    Element* pOtherParent = pOther->m_pParent;
    Element* pParent = m_pParent;
    unsigned int uiOther = GetChildIndex(pOtherParent, pOther);
    unsigned int uiThis = GetChildIndex(pParent, this);
    pOtherParent->m_vChildren[uiOther] = this;
    pParent->m_vChildren[uiThis] = pOther;
    pOther->ReattachToParent(pParent);
    ReattachToParent(pOtherParent);
}
