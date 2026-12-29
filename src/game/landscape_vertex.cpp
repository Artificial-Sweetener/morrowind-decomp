// Landscape: a vertex of a square and its normal, from the packed arrays or
// from the shapes made of them.
#include <game/cell.h>
#include <game/landscape_geometry.h>
#include <game/node_children.h>
#include <game/tri_shape.h>

static inline TriShapeData* GetShapeData(NiNode* pSquare, int iVertex) {
    return ((TriShape*)NODE_CHILDREN(pSquare)->GetAt(g_akLandShapeVertices[iVertex].m_cShape))->m_pData;
}

static inline NiPoint3 UnpackVertex(Short3 kPacked) {
    return NiPoint3(kPacked.x, kPacked.y, kPacked.z);
}

static inline NiPoint3 UnpackNormal(SignedByte3 kPacked) {
    return NiPoint3(kPacked.x * (1.0f / 127.0f), kPacked.y * (1.0f / 127.0f), kPacked.z * (1.0f / 127.0f));
}

void Landscape::GetVertex(int iSquare, int iVertex, NiPoint3* pVertex) {   // 0x004ca9e0
    if (m_apVertices && m_apVertices[iSquare]) {
        *pVertex = UnpackVertex(m_apVertices[iSquare][iVertex]);
    } else if (m_apSquareNodes && m_apSquareNodes[iSquare]) {
        *pVertex = GetShapeData(m_apSquareNodes[iSquare], iVertex)->m_pVertices[g_akLandShapeVertices[iVertex].m_cVertex];
    } else {
        *pVertex = NiPoint3(0.0f, 0.0f, -2048.0f);
    }
}

void Landscape::GetVertexNormal(int iSquare, int iVertex, NiPoint3* pNormal) {   // 0x004caaf0
    if (m_apNormals && m_apNormals[iSquare]) {
        *pNormal = UnpackNormal(m_apNormals[iSquare][iVertex]);
    } else if (m_apSquareNodes && m_apSquareNodes[iSquare]) {
        *pNormal = GetShapeData(m_apSquareNodes[iSquare], iVertex)->m_pNormals[g_akLandShapeVertices[iVertex].m_cVertex];
    } else {
        *pNormal = NiPoint3(0.0f, 0.0f, 1.0f);
    }
}
