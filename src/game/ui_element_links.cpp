// Finding the link in a text that the mouse points at.
#include <math.h>
#include <limits.h>
#include <game/font.h>
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_transform.h>
#include <game/tri_shape.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>

extern UI_ID g_idPartHyperText_disabled;   // 0x007d7cf4

static inline int Round(float f) { return (int)floor(f + 0.5f); }

// A screen coordinate moved by a shape's own.
static inline int AddRound(int i, float f) { return i + Round(f); }

static inline TriShape* AsTriShape(NiAVObject* pObject) {
    if (pObject) return (TriShape*)(IsKindOf(pObject, &NiTriShape::m_RTTI) ? pObject : 0);
    return 0;
}

// The child of a text whose letters are nearest to the point, unless they are all
// further away than half a line; null if this is not (part of) a text with links.
//
// NOT MATCHING YET (0x00587e20): 758 bytes of 758, 69 of them different. ESI and
// EDI are exchanged for "this" and the loop counters, and one spill of the shape's
// position comes two instructions early. Tried: the position copied whole, by member
// in five orders and through a reference; the distance from named differences, from
// a helper and written out (this one is the closest); eight forms of AddRound; a
// for loop with continue; about 1,000 random rewrites.
Element* Element::FindLinkAt(int iX, int iY) {   // 0x00587e20
    Element* pText = this;
    if (m_iContentType != UI_PROPERTY_TEXT) return 0;
    if (m_pParent->m_iContentType == UI_PROPERTY_TEXT) pText = m_pParent;
    if (pText->m_vChildren.size() == 0) return 0;
    int iReach = (int)floor(((Font*)g_pWorldController->m_apFonts[(int)pText->m_pUnknown15C])->m_fLineHeight * 0.5f + 1.5f);
    int iNearest = INT_MAX;
    Element* pNearest = 0;
    Element** pp = pText->m_vChildren.begin();
    while (pp != pText->m_vChildren.end()) {
        Element* pLink = *pp;
        PropertyKey kDisabled;
        kDisabled.m_id = g_idPartHyperText_disabled;
        if (pLink->GetProperty(kDisabled, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
            pp++;
            continue;
        }
        NiNode* pNode = (NiNode*)pLink->m_pSceneNode;
        int iDistance = INT_MAX;
        int iVertices = 0;   // counted but never used
        for (unsigned int i = 0; i < NODE_CHILDREN(pNode)->GetSize(); i++) {
            TriShape* pShape = AsTriShape(NODE_CHILDREN(pNode)->GetAt(i));
            if (!pShape) continue;
            NiPoint3* pVertex = pShape->m_pData->m_pVertices;
            NiPoint3 kPosition;
            kPosition.x = NODE_TRANSFORM(pShape)->m_kLocalPosition.x;
            kPosition.y = NODE_TRANSFORM(pShape)->m_kLocalPosition.y;
            kPosition.z = NODE_TRANSFORM(pShape)->m_kLocalPosition.z;
            int iShapeX = AddRound(pText->m_iAbsoluteX, kPosition.x);
            int iShapeY = AddRound(pText->m_iAbsoluteY, kPosition.z);
            for (int j = 0; j < pShape->m_pData->m_usVertices; j++, pVertex++, iVertices++) {
                int iPointX = Round(pVertex->x + iShapeX);
                int iPointY = Round(pVertex->z + iShapeY);
                int iLength = (int)floor(sqrt((double)((iPointX - iX) * (iPointX - iX) + (iPointY - iY) * (iPointY - iY))) + 0.5);
                if (iDistance >= iLength) iDistance = iLength;
            }
        }
        if (iDistance < iReach && iDistance < iNearest) {
            pNearest = pLink;
            iNearest = iDistance;
        }
        pp++;
    }
    return pNearest;
}
