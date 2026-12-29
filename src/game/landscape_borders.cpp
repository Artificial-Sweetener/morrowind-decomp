// Landscape: a line around the cell, which the editor shows.
#include <stdio.h>
#include <game/cell.h>
#include <game/landscape_geometry.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/string_buffer.h>
#include <game/texture_decals.h>

#define FIELD_SIZE 128.0f
#define ABOVE_LAND 5.0f

enum {
    LAST_VERTEX = LAND_CELL_SIDE - 1,
    BORDER_VERTICES = 4 * LAST_VERTEX
};

// NiLines, a shape of line segments, as far as it is used here.
class LineShape : public NiAVObject {
public:
    // Takes over the arrays. pbConnected: whether a line leads from each vertex to the next.
    LineShape(unsigned short usVertices, NiPoint3* pVertices, PackedColor* pColors, TexturePoint* pTexture, bool* pbConnected);   // 0x006da790

    char m_padEnd[0xAC - sizeof(NiAVObject)];
};
MW_ASSERT_SIZE(LineShape, 0xAC);

static inline NiNode* ToNode(NiAVObject* pObject) {
    return (NiNode*)(((KindOfObject*)pObject)->IsKindOf(&NiNode::m_RTTI) ? pObject : 0);
}

// NOT MATCHING YET (0x004ce0e0): 30 of 1211 bytes. The original tests the scene
// node with test ebx, ebx where this compares it with the zero in esi, and it uses
// other stack slots for the arrays and the outer counter.
void Landscape::ShowBorders(unsigned char ucShow) {   // 0x004ce0e0
    int iVertex = 0;
    if (!m_spSceneNode) return;
    NiNode* pNode = ToNode(m_spSceneNode);
    if (m_spBorders) {
        pNode->DetachChild(m_spBorders);
        m_spBorders = 0;
    }
    if (!ucShow) {
        pNode->Update(0.0f, false, true);
        return;
    }
    NiPoint3* pVertices = new NiPoint3[BORDER_VERTICES];
    PackedColor* pColors = new PackedColor[BORDER_VERTICES];
    bool* pbConnected = new bool[BORDER_VERTICES];
    for (int iX = 0; iX < LAND_CELL_SIDE; iX++) {
        for (int iY = 0; iY < LAND_CELL_SIDE; iY++) {
            if (iX == 0 || iY == 0 || iX == LAST_VERTEX || iY == LAST_VERTEX) {
                if (iY == 0) iVertex = iX;
                else if (iX == LAST_VERTEX) iVertex = iY + LAST_VERTEX;
                else if (iY == LAST_VERTEX) iVertex = 3 * LAST_VERTEX - iX;
                else if (iX == 0) iVertex = 4 * LAST_VERTEX - iY;
                // Black and yellow in turn.
                pColors[iVertex] = PackedColor(iVertex % 2, iVertex % 2, 0.0f, 1.0f);
                pbConnected[iVertex] = true;
                NiPoint3 kInCell(iX * FIELD_SIZE, iY * FIELD_SIZE, 0.0f);
                const NiPoint3& kCell = NODE_TRANSFORM(m_spSceneNode)->GetLocalPosition();
                NiPoint3 kPosition(kInCell.x + kCell.x, kInCell.y + kCell.y, kInCell.z + kCell.z);
                float fHeight;
                LandPoint kPoint;
                if (FindPoint(&kPoint, &kPosition, false)) GetHeightAt(&kPoint, &fHeight);
                kPosition.z = fHeight + ABOVE_LAND;
                const NiPoint3& kOrigin = NODE_TRANSFORM(m_spSceneNode)->GetLocalPosition();
                pVertices[iVertex] = NiPoint3(kPosition.x - kOrigin.x, kPosition.y - kOrigin.y, kPosition.z - kOrigin.z);
            }
        }
    }
    m_spBorders = new LineShape(BORDER_VERTICES, pVertices, pColors, 0, pbConnected);
    char* pcName = g_kThreadSafeStringBuffer.Get();
    sprintf(pcName, "land (%i, %i) bound", m_iGridX, m_iGridY);
    NODE_PROPERTIES(m_spBorders)->SetName(pcName);

    TexturingProperty* pTexturing = new TexturingProperty;
    SetBaseMap(pTexturing, 0);
    ((DecalProperty*)pTexturing)->RemoveDecalMap(0);
    NODE_PROPERTIES(m_spBorders)->AttachProperty(pTexturing);

    VertexColorProperty* pColoring = new VertexColorProperty;
    pColoring->SetName(pcName);
    pColoring->SetSourceMode(VertexColorProperty::SOURCE_EMISSIVE);
    pColoring->SetLightingMode(VertexColorProperty::LIGHTING_EMISSIVE);
    NODE_PROPERTIES(m_spBorders)->AttachProperty(pColoring);

    pNode->AttachChild(m_spBorders, true);
    pNode->UpdateProperties();
    pNode->UpdateEffects();
    pNode->Update(0.0f, false, true);
}
