// WorldController: helpers that go through a whole scene.
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/screen_polygon.h>
#include <game/tri_shape.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>

void WorldController::DetachAllChildren(NiNode* pNode) {   // 0x0040f4f0
    if (!pNode) return;
    for (unsigned int i = 0; i < NODE_CHILDREN(pNode)->GetSize(); i++) {
        NiPointer<NiAVObject> spChild = NODE_CHILDREN(pNode)->GetAt(i);
        if (spChild) {
            if (IsNode(spChild)) DetachAllChildren(AsNode(spChild));
            ((DetachingNode*)pNode)->DetachChildAt(i);
        }
    }
}

// Null if it is not a mesh of triangles.
static inline TriShape* AsTriShape(NiAVObject* pObject) {
    return (TriShape*)(((KindOfObject*)pObject)->IsKindOf(&NiTriBasedGeom::m_RTTI) ? pObject : 0);
}

void WorldController::SetVertexColors(NiNode* pNode, PackedColor kColor, bool bSetColor, bool bSetAlpha, bool bAdd) {   // 0x0040fcd0
    if (!pNode) return;
    for (unsigned short i = 0; NODE_CHILDREN(pNode)->GetSize() > i; i++) {
        NiAVObject* pChild = NODE_CHILDREN(pNode)->GetAt(i);
        if (!pChild) continue;
        if (IsKindOf(pChild, &NiTriBasedGeom::m_RTTI)) {
            TriShape* pShape = AsTriShape(pChild);
            PackedColor* pColor = pShape->m_pData->m_pColors;
            int iVertices = pShape->m_pData->m_usVertices;
            if (!pColor) {
                pShape->m_pData->CreateColors(false);
                pColor = pShape->m_pData->m_pColors;
                for (int j = 0; j < iVertices; j++) pColor[j] = PackedColor::BLACK;
            }
            for (int j = 0; j < iVertices; j++) {
                if (bAdd) {
                    if (bSetColor) {
                        pColor->SetRed(pColor->GetRed() + kColor.GetRed());
                        pColor->SetGreen(pColor->GetGreen() + kColor.GetGreen());
                        pColor->SetBlue(pColor->GetBlue() + kColor.GetBlue());
                    }
                    if (bSetAlpha) pColor->SetAlpha(pColor->GetAlpha() + kColor.GetAlpha());
                } else {
                    if (bSetColor) {
                        pColor->SetRed(kColor.GetRed());
                        pColor->SetGreen(kColor.GetGreen());
                        pColor->SetBlue(kColor.GetBlue());
                    }
                    if (bSetAlpha) pColor->SetAlpha(kColor.GetAlpha());
                }
                pColor++;
            }
            pShape->UpdateWorldVertices();
            pShape->m_pData->MarkChanged();
        } else if (IsNode(pChild)) {
            NiNode* pChildNode = AsNode(pChild);
            SetVertexColors(pChildNode, kColor, bSetColor, bSetAlpha, bAdd);
        }
    }
}
