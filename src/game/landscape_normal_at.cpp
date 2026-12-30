// Landscape: the normal of the triangle under a point.
#include <game/cell.h>
#include <game/collision_vector.h>
#include <game/node_transform.h>
#include <game/point_argument.h>
#include <ni/NiPoint3.h>

#define SQUARE_SIZE 2048.0f

static inline float CellToWorld(int iCell) {
    float fPosition = iCell * 8192;
    return fPosition;
}

// The middle of a square, where its vertices are counted from.
static inline NiPoint3 GetSquarePosition(const Landscape* pLand, int iSquare) {
    NiPoint3 kSquare;
    if (pLand->m_apSquareNodes) {
        kSquare = NODE_TRANSFORM(pLand->m_apSquareNodes[iSquare])->GetWorldPosition();
    } else {
        NiPoint3 kCell;
        kCell.x = CellToWorld(pLand->m_iGridX);
        kCell.y = CellToWorld(pLand->m_iGridY);
        kSquare.z = 0.0f;
        kSquare.x = iSquare % 4 * SQUARE_SIZE + kCell.x + 1024.0f;
        kSquare.y = iSquare / 4 * SQUARE_SIZE + kCell.y + 1024.0f;
    }
    return kSquare;
}

static inline NiPoint3 Sum(const NiPoint3& kA, const NiPoint3& kB) {
    return NiPoint3(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
}

static inline void Subtract(NiPoint3& kPoint, const NiPoint3& kOther) {
    kPoint.x -= kOther.x;
    kPoint.y -= kOther.y;
    kPoint.z -= kOther.z;
}

static inline bool IsSamePoint(const NiPoint3& kA, const NiPoint3& kB) {
    return kA.x == kB.x && kA.y == kB.y && kA.z == kB.z;
}

static inline NiPoint3 Cross(const NiPoint3& kA, const NiPoint3& kB) {
    return NiPoint3(kA.y * kB.z - kA.z * kB.y, kA.z * kB.x - kA.x * kB.z, kA.x * kB.y - kA.y * kB.x);
}

// Cross, where the original no longer expands the constructor.
static inline CollisionVector CrossCalled(const NiPoint3& kA, const NiPoint3& kB) {
    return CollisionVector(kA.y * kB.z - kA.z * kB.y, kA.z * kB.x - kA.x * kB.z, kA.x * kB.y - kA.y * kB.x);
}

static inline CollisionVector Normalized(const NiPoint3& kVector) {
    float fLength = kVector.Length();
    if (fLength > 0.000001f) return (const CollisionVector&)kVector / fLength;
    return CollisionVector(0.0f, 0.0f, 0.0f);
}

bool Landscape::GetNormalAtPosition(const NiPoint3* pPoint, NiPoint3* pNormal) {   // 0x004ccc30
    LandPoint kPoint;
    if (!FindPoint(&kPoint, pPoint, false)) return false;
    NiPoint3 kVertex;
    GetVertex(kPoint.m_iSquare, kPoint.m_iNearestVertex, &kVertex);
    if (IsSamePoint(Sum(kVertex, GetSquarePosition(this, kPoint.m_iSquare)), *pPoint)) {
        GetVertexNormal(kPoint.m_iSquare, kPoint.m_iNearestVertex, pNormal);
        return true;
    }
    NiPoint3 kFirst;
    NiPoint3 kSide1;
    GetVertex(kPoint.m_iSquare, kPoint.m_aiVertices[0], &kSide1);
    GetVertex(kPoint.m_iSquare, kPoint.m_aiVertices[1], &kFirst);
    NiPoint3& kFromFirst = kSide1;   // through a reference: decides which side the cross products load first
    Subtract(kFromFirst, kFirst);
    {
        NiPoint3 kSecond;
        NiPoint3 kSide2;
        GetVertex(kPoint.m_iSquare, kPoint.m_aiVertices[0], &kSide2);
        GetVertex(kPoint.m_iSquare, kPoint.m_aiVertices[2], &kSecond);
        Subtract(kSide2, kSecond);
        if ((kPoint.m_bOddField && !kPoint.m_bUpperTriangle) || (!kPoint.m_bOddField && kPoint.m_bUpperTriangle)) {
            *pNormal = Normalized(Cross(kSide1, kSide2));
        } else {
            *(PointArgument*)pNormal = Normalized(CrossCalled(kSide2, kSide1));
        }
    }
    return true;
}
