// Adding children to a UI element and taking them out, with their scene nodes.
#include <game/ui_element_layout.h>
#include <game/ui_element_nodes.h>

void Element::DetachChildNodes(NiNode* pNode) {   // 0x0057b620
    for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); pp++) {
        Element* pChild = *pp;
        if (!pChild->m_pSceneNode) pChild->DetachChildNodes(pNode);
        else pNode->DetachChild(pChild->m_pSceneNode);
    }
    CompactChildren(pNode);
}

// Returns UI_PROPERTY_ERR_SUCCESS, or an error if there is no such child.
short Element::RemoveChild(Element* pChild) {   // 0x0057b4a0
    if (!pChild) return UI_PROPERTY_ERR_NULL_POINTER;
    Element** pp = m_vChildren.begin();
    while (pp != m_vChildren.end() && *pp != pChild) pp++;
    if (pp == m_vChildren.end()) return UI_PROPERTY_ERR_DOES_NOT_EXIST;
    Element* pRemoved = *pp;
    NiNode* pNode = GetParentNode(pChild);
    if (pChild->m_pSceneNode) {
        pNode->DetachChild(pChild->m_pSceneNode);
        CompactChildren(pNode);
    } else {
        pChild->DetachChildNodes(pNode);
    }
    m_vChildren.erase(pp);
    // An original mistake: rend() is the place before the first child, not the last one.
    if (m_pLastChild == pRemoved) m_pLastChild = *m_vChildren.rend();
    return UI_PROPERTY_ERR_SUCCESS;
}

static inline UI_ID GetID(const PropertyValue& kValue) { return kValue.m_eProperty; }

// With UI_PROPERTY_SHUNT_CHILDREN set, the child goes to the descendant named there.
Element** Element::AttachChild(Element* pChild, Element** ppBefore) {   // 0x0057b740
    Element* pTarget = this;
    Element** ppAdded = 0;
    if (PropertyTypeOf(this, UI_PROPERTY_SHUNT_CHILDREN)) {
        pTarget = FindChild(GetID(GetProperty(UI_PROPERTY_SHUNT_CHILDREN, 0x10, 0, 0)));
        if (!pTarget) pTarget = this;
    }
    if (ppBefore) ppAdded = pTarget->m_vChildren.insert(ppBefore, pChild);
    else pTarget->m_vChildren.push_back(pChild);
    pTarget->m_pLastChild = pChild;
    pChild->m_pParent = pTarget;
    NiNode* pNode = GetParentNode(pChild);
    if (pChild->m_pSceneNode) pNode->AttachChild(pChild->m_pSceneNode, true);
    if (!ppAdded) return pTarget->m_vChildren.end();
    return ppAdded;
}
