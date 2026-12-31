// Scene geometry for a path grid point and its connections.
#include <math.h>
#include <game/cell.h>
#include <game/empty_node.h>
#include <game/node_children.h>
#include <game/node_transform.h>
#include <game/screen_polygon.h>
#include <game/ni_point2.h>
#include <game/tri_shape.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

class PathGridMarkerShape : public TriShape {
public:
    PathGridMarkerShape(unsigned short usVertices, NiPoint3* pVertices, NiPoint3* pNormals, PackedColor* pColors, NiPoint2* pTexture,
                        unsigned short usTriangles, unsigned short* pusTriangles, int iUnknown);   // 0x006e4dd0

    virtual void SetModelData(TriShapeData* pData);   // 0x94
    virtual void UpdateModelNormals();                // 0x98
};

// NiLines owns the arrays passed to its constructor.
class PathGridLineShape : public NiAVObject {
public:
    PathGridLineShape(unsigned short usVertices, NiPoint3* pVertices, PackedColor* pColors, NiPoint2* pTexture, bool* pbConnected);   // 0x006da790

    char m_padEnd[0xAC - sizeof(NiAVObject)];
};
MW_ASSERT_SIZE(PathGridLineShape, 0xAC);

static inline int IndexInPathGrid(IteratedList* pNodes, PathGridNode* pPoint) {
    if (!pNodes) return -1;
    return pNodes->IndexOf(pPoint);
}

static inline int IndexInPathGrid(PathGridNode* pPoint) {
    if (!pPoint->m_pPathGrid) return -1;
    return IndexInPathGrid(&pPoint->m_pPathGrid->m_kNodes, pPoint);
}

static inline void ClearPointScene(PathGridNode* pPoint) {
    if (pPoint->m_pSceneNode) {
        for (unsigned int i = 0; i < NODE_CHILDREN(pPoint->m_pSceneNode)->GetSize(); i++) {
            ((DetachingNode*)pPoint->m_pSceneNode)->DetachChildAt(i);
        }
        pPoint->m_pPathGrid->m_spSceneNode->DetachChild(pPoint->m_pSceneNode);
        pPoint->m_pSceneNode = 0;
    }
}

static inline void SetPathGridNodeIndex(IteratedList* pNodes, PathGridNode* pPoint, int& iIndex) {
    if (!pNodes) {
        iIndex = -1;
    } else {
        iIndex = pNodes->IndexOf(pPoint);
    }
}

static inline void GetPathGridNodeIndex(PathGridNode* pPoint, int& iIndex) {
    if (!pPoint->m_pPathGrid) {
        iIndex = -1;
    } else {
        SetPathGridNodeIndex(&pPoint->m_pPathGrid->m_kNodes, pPoint, iIndex);
    }
}

static inline float PathGridPointX(const NiPoint3& kPoint) { return kPoint.x; }
static inline float PathGridPointY(const NiPoint3& kPoint) { return kPoint.y; }

static inline void UnitizePathGridDirection(NiPoint3& kDirection) {
    float fSquared = kDirection.x * kDirection.x + kDirection.y * kDirection.y + kDirection.z * kDirection.z;
    float fLength = (float)sqrt(fSquared);
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        float fX = PathGridPointX(kDirection);
        float fY = PathGridPointY(kDirection);
        kDirection.x = fX * fInverse;
        kDirection.y = fY * fInverse;
        kDirection.z *= fInverse;
    } else {
        kDirection.x = 0.0f;
        kDirection.y = 0.0f;
        kDirection.z = 0.0f;
    }
}

static inline void InstallConnectionShape(NiNode* pSceneNode, NiAVObject* pLines) {
    ((DetachingNode*)pSceneNode)->SetChildAt(1, pLines);
}

// Keep the nested reference release in InstallConnectionShape out of line.
#pragma inline_depth(2)
void PathGridNode::Show(NiNode* pParent, bool bShowConnections) {   // 0x004f32b0
    if (!pParent) return;

    int iLines = 0;
    int iIndex;
    GetPathGridNodeIndex(this, iIndex);
    // Read Z, Y and X separately before constructing the point.
    float fGridZ = (float)m_iZ;
    float fGridY = (float)m_iY;
    float fGridX = (float)m_iX;
    NiPoint3 kPosition(fGridX, fGridY, fGridZ);
    kPosition.z += 5.0;
    if (bShowConnections) {
        iLines = m_pConnections->GetCount();
    } else {
        for (IteratedList::Node* pLink = m_pConnections->GetFirst(); pLink; pLink = m_pConnections->GetNext()) {
            PathGridNode* pPoint = *(PathGridNode**)pLink->GetData();
            if (pPoint && IndexInPathGrid(pPoint) > iIndex) iLines++;
        }
    }

    ClearPointScene(this);
    m_pSceneNode = new EmptyNode;

    const float fRadius = 30.0f;
    const float fHeight = 42.0f;
    NiPoint3* pMarkerVertices = new NiPoint3[6];
    pMarkerVertices[0] = NiPoint3(0.0f, 0.0f, fHeight);
    pMarkerVertices[1] = NiPoint3(-fRadius, fRadius, 0.0f);
    pMarkerVertices[2] = NiPoint3(fRadius, fRadius, 0.0f);
    pMarkerVertices[3] = NiPoint3(fRadius, -fRadius, 0.0f);
    pMarkerVertices[4] = NiPoint3(-fRadius, -fRadius, 0.0f);
    pMarkerVertices[5] = NiPoint3(0.0f, 0.0f, -fHeight);

    PackedColor kMarkerColor;
    kMarkerColor = PackedColor(1.0f, 0.0f, 0.0f, 1.0f);
    PackedColor* pMarkerColors = new PackedColor[6];
    pMarkerColors[0] = kMarkerColor;
    pMarkerColors[1] = kMarkerColor;
    pMarkerColors[2] = kMarkerColor;
    pMarkerColors[3] = kMarkerColor;
    pMarkerColors[4] = kMarkerColor;
    pMarkerColors[5] = kMarkerColor;

    unsigned short* pusIndices = new unsigned short[24];
    pusIndices[0] = 0;
    pusIndices[1] = 2;
    pusIndices[2] = 1;
    pusIndices[3] = 0;
    pusIndices[4] = 3;
    pusIndices[5] = 2;
    pusIndices[6] = 0;
    pusIndices[7] = 4;
    pusIndices[8] = 3;
    pusIndices[9] = 0;
    pusIndices[10] = 1;
    pusIndices[11] = 4;
    pusIndices[12] = 1;
    pusIndices[13] = 2;
    pusIndices[14] = 5;
    pusIndices[15] = 2;
    pusIndices[16] = 3;
    pusIndices[17] = 5;
    pusIndices[18] = 3;
    pusIndices[19] = 4;
    pusIndices[20] = 5;
    pusIndices[21] = 4;
    pusIndices[22] = 1;
    pusIndices[23] = 5;

    NiPoint2* pMarkerTexture = new NiPoint2[6];
    NiPoint3* pMarkerNormals = new NiPoint3[6];
    PathGridMarkerShape* pMarker = new PathGridMarkerShape(6, pMarkerVertices, pMarkerNormals, pMarkerColors, pMarkerTexture, 8, pusIndices, 0);
    NODE_TRANSFORM(pMarker)->SetLocalPosition(kPosition);
    pMarker->UpdateModelNormals();
    ((DetachingNode*)m_pSceneNode)->SetChildAt(0, pMarker);

    if (iLines) {
        int iVertices = 4 * iLines;
        NiPoint3* pVertices = new NiPoint3[iVertices];
        PackedColor* pColors = new PackedColor[iVertices];
        NiPoint2* pTexture = new NiPoint2[iVertices];
        bool* pbConnected = new bool[iVertices];
        int iVertex = 0;
        for (IteratedList::Node* pLink = m_pConnections->GetFirst(); pLink; pLink = m_pConnections->GetNext()) {
            PathGridNode* pPoint = *(PathGridNode**)pLink->GetData();
            if (pPoint && (IndexInPathGrid(pPoint) > iIndex || bShowConnections)) {
                NiPoint3 kGrid((float)pPoint->m_iX, (float)pPoint->m_iY, (float)pPoint->m_iZ);
                NiPoint3 kOther(kGrid.x, kGrid.y, kGrid.z + 5.0f);
                NiPoint3 kDirection(kPosition.x - kOther.x, kPosition.y - kOther.y, kPosition.z - kOther.z);
                UnitizePathGridDirection(kDirection);
                // Draw one line on each side of the connection.
                NiPoint3 kOffset(kDirection.y, -kDirection.x, 0.0f);
                kOffset.x *= fRadius;
                kOffset.y *= fRadius;
                pVertices[iVertex].NiPoint3::NiPoint3(kPosition.x - kOffset.x, kPosition.y - kOffset.y, kPosition.z - kOffset.z);
                pbConnected[iVertex] = true;
                pColors[iVertex++] = PackedColor(1.0f, 1.0f, 0.0f, 1.0f);
                pVertices[iVertex].NiPoint3::NiPoint3(kOther.x - kOffset.x, kOther.y - kOffset.y, kOther.z - kOffset.z);
                pbConnected[iVertex] = false;
                pColors[iVertex++] = PackedColor(1.0f, 1.0f, 0.0f, 1.0f);
                pVertices[iVertex].NiPoint3::NiPoint3(kPosition.x + kOffset.x, kPosition.y + kOffset.y, kPosition.z + kOffset.z);
                pbConnected[iVertex] = true;
                pColors[iVertex++] = PackedColor(1.0f, 1.0f, 0.0f, 1.0f);
                pVertices[iVertex].NiPoint3::NiPoint3(kOther.x + kOffset.x, kOther.y + kOffset.y, kOther.z + kOffset.z);
                pbConnected[iVertex] = false;
                pColors[iVertex++] = PackedColor(1.0f, 1.0f, 0.0f, 1.0f);
            }
        }
        PathGridLineShape* pLines = new PathGridLineShape(iVertices, pVertices, pColors, pTexture, pbConnected);
        InstallConnectionShape(m_pSceneNode, pLines);
    }

    pParent->AttachChild(m_pSceneNode, true);
    SetNodeName(iIndex);
}
