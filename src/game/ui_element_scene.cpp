// The scene nodes of UI elements: hanging them under each other, and keeping
// their position, colour and content up to date.
#include <game/node_cast.h>
#include <game/node_transform.h>
#include <game/sky_shape.h>
#include <game/tri_shape.h>
#include <game/ui_element_nodes.h>
#include <ni/NiClasses.h>

static inline TriShape* AsTriShape(NiAVObject* pObject) {
    if (pObject) return (TriShape*)(IsKindOf(pObject, &NiTriShape::m_RTTI) ? pObject : 0);
    return 0;
}

// Hangs the nodes of pElement's children under its own node again, where the
// contents have not changed. Called on the element the update started from.
void Element::ReattachChildNodes(Element* pElement) {   // 0x005837e0
    NiNode* pNode = (NiNode*)pElement->m_pSceneNode;
    for (Element** pp = pElement->m_vChildren.begin(); pp != pElement->m_vChildren.end(); pp++) {
        Element* pChild = *pp;
        if (pChild->m_bFlagContentChanged) continue;
        NiAVObject* pChildNode = pChild->m_pSceneNode;
        if (pChildNode && pNode) {
            pNode->DetachChild(pChildNode);
            CompactChildren(pNode);
            pNode->AttachChild(pChildNode, true);
        } else {
            ReattachChildNodes(pChild);
        }
    }
}

// The game expands these two in UpdateNodes; ui_element_colour.cpp and
// ui_element.cpp have the copies that are called.
inline void Element::SetSceneNodeCulled(bool bShown) {
    NiAVObject* pNode = m_pSceneNode;
    Element* pParent = m_pParent;
    if (pNode && pParent && pParent->m_iClipMinX < pParent->m_iClipMaxX &&
        pParent->m_iClipMinY < pParent->m_iClipMaxY) {
        pNode->SetAppCulled(!bShown);
        return;
    }
    for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); ) (*pp++)->SetSceneNodeCulled(bShown);
}

inline void Element::UpdateLayoutContent() {
    int iType = m_iContentType;
    if (iType == UI_PROPERTY_MODEL) {
        UpdateModelContent();
        ReattachChildNodes(this);
    } else if (iType == UI_PROPERTY_TEXT) {
        UpdateTextContent(0);
        ReattachChildNodes(this);
    } else if (iType == UI_PROPERTY_IMAGE) {
        UpdateImageContent();
        ReattachChildNodes(this);
    } else if (iType == UI_PROPERTY_RECT) {
        UpdateRectContent();
        ReattachChildNodes(this);
    }
    m_bFlagContentChanged = false;
}

// Applies what changed in this element and those below it to their nodes:
// whether they are shown, the colour and the content.
void Element::UpdateNodes() {   // 0x00586a00
    SetSceneNodeCulled(m_bVisible);
    if (m_bVisible) {
        if (m_bFlagColourChanged) UpdateSceneColour();
        if (m_bFlagContentChanged) UpdateLayoutContent();
        if (m_bVisible) {
            for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); ) (*pp++)->UpdateNodes();
        }
    }
}

// The node's position is relative to the next node above. The picture's own
// first vertex says how deep it lies.
void Element::UpdateScreenPosition() {   // 0x00587050
    if (!m_bVisible) return;
    NiNode* pNode = (NiNode*)m_pSceneNode;
    if (!pNode) return;
    int iX = m_iPositionX;
    int iY = m_iPositionY;
    NiNode* pNodeAbove = GetNodeOrAbove(m_pParent);
    Element* pParent = m_pParent;
    while (pParent && pParent->m_pSceneNode != pNodeAbove) {
        iX += pParent->m_iPositionX;
        iY += pParent->m_iPositionY;
        pParent = pParent->m_pParent;
    }
    float fDepth = 0.0f;
    TriShape* pShape = AsTriShape(NODE_CHILDREN(pNode)->GetAt(0));
    if (pShape) fDepth = pShape->m_pData->m_pVertices[0].y;
    NODE_TRANSFORM(pNode)->SetLocalPosition(NiPoint3((float)iX, fDepth, (float)iY));
}

// Gives every vertex of the element's shapes its colour.
void Element::UpdateSceneColour() {   // 0x00583950
    NiNode* pNode = (NiNode*)m_pSceneNode;
    if (!pNode) return;
    float fRed = m_fRed;
    float fGreen = m_fGreen;
    float fBlue = m_fBlue;
    float fAlpha = m_fAlpha;
    if (fRed > 1.0f) fRed = 1.0f;
    if (fGreen > 1.0f) fGreen = 1.0f;
    if (fBlue > 1.0f) fBlue = 1.0f;
    if (fAlpha > 1.0f) fAlpha = 1.0f;
    if (fRed < 0.0f) fRed = 0.0f;
    if (fGreen < 0.0f) fGreen = 0.0f;
    if (fBlue < 0.0f) fBlue = 0.0f;
    if (fAlpha < 0.0f) fAlpha = 0.0f;
    for (unsigned int i = 0; i < NODE_CHILDREN(pNode)->GetSize(); i++) {
        TriShape* pShape = AsTriShape(NODE_CHILDREN(pNode)->GetAt(i));
        if (!pShape) continue;
        SkyVertexColor* pColor = (SkyVertexColor*)pShape->m_pData->m_pColors;
        if (pColor) {
            for (int j = 0; j < pShape->m_pData->m_usVertices; j++, pColor++) {
                pColor->SetRed(fRed);
                pColor->SetGreen(fGreen);
                pColor->SetBlue(fBlue);
                pColor->SetAlpha(fAlpha);
            }
        }
        pShape->m_pData->MarkChanged();
    }
    m_bFlagColourChanged = false;
}
