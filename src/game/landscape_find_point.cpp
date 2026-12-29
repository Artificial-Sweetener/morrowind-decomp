// Landscape: finding a point in the land.
#include <math.h>
#include <game/cell.h>
#include <game/landscape_geometry.h>
#include <game/node_transform.h>
#include <game/util.h>

#define CELL_SIZE 8192.0f
#define SQUARE_SIZE 2048.0f
#define FIELD_SIZE 128.0f

struct Point2 {
    Point2(float fX, float fY) {
        x = fX;
        y = fY;
    }
    float GetDistance(const Point2& kOther) const {
        float fX = kOther.x - x;
        float fY = kOther.y - y;
        return (float)sqrt(fX * fX + fY * fY);
    }
    float x;
    float y;
};

bool Landscape::FindPoint(LandPoint* pResult, const NiPoint3* pPoint, bool bNearestVertex) {   // 0x004cc750
    float fCellX = m_iGridX * CELL_SIZE;
    float fCellY = m_iGridY * CELL_SIZE;
    if (!m_apVertices && !m_apSquareNodes) return false;
    if (pPoint->x < fCellX || fCellX + CELL_SIZE < pPoint->x || pPoint->y < fCellY || fCellY + CELL_SIZE < pPoint->y) return false;
    pResult->m_fInCellX = pPoint->x - fCellX;
    pResult->m_fInCellY = pPoint->y - fCellY;
    // A point on the far edge of a square belongs to that one.
    pResult->m_iSquareX = pResult->m_fInCellX * (1.0f / 2048.0f);
    if ((int)pResult->m_fInCellX % 2048 == 0 && (int)pResult->m_fInCellX) pResult->m_iSquareX--;
    pResult->m_iSquareY = pResult->m_fInCellY * (1.0f / 2048.0f);
    if ((int)pResult->m_fInCellY % 2048 == 0 && (int)pResult->m_fInCellY) pResult->m_iSquareY--;
    pResult->m_iSquare = pResult->m_iSquareX + pResult->m_iSquareY * 4;
    float fSquareX = pResult->m_iSquareX * 16 * FIELD_SIZE + fCellX;
    float fSquareY = pResult->m_iSquareY * 16 * FIELD_SIZE + fCellY;
    pResult->m_fInSquareX = pPoint->x - fSquareX;
    pResult->m_fInSquareY = pPoint->y - fSquareY;
    NiPoint3 kCentre;
    if (m_apSquareNodes) {
        kCentre = NODE_TRANSFORM(m_apSquareNodes[pResult->m_iSquare])->GetWorldPosition();
    } else {
        NiPoint3 kCell;
        kCell.x = m_iGridX * 8192;
        kCell.y = m_iGridY * 8192;
        kCentre.z = 0.0f;
        kCentre.x = pResult->m_iSquare % 4 * SQUARE_SIZE + kCell.x + 1024.0f;
        kCentre.y = pResult->m_iSquare / 4 * SQUARE_SIZE + kCell.y + 1024.0f;
    }
    pResult->m_iFieldX = pResult->m_fInSquareX * (1.0f / 128.0f);
    int iX = pResult->m_fInSquareX;
    if (iX % 128 == 0 && iX) pResult->m_iFieldX--;
    pResult->m_iFieldY = pResult->m_fInSquareY * (1.0f / 128.0f);
    int iY = pResult->m_fInSquareY;
    if (iY % 128 == 0 && iY) pResult->m_iFieldY--;
    float fFieldX = pResult->m_iFieldX * FIELD_SIZE;
    pResult->m_fInFieldX = pPoint->x - (fFieldX + fSquareX);
    float fFieldY = pResult->m_iFieldY * FIELD_SIZE;
    pResult->m_fInFieldY = pPoint->y - (fFieldY + fSquareY);
    pResult->m_iShape = pResult->m_iFieldX / 4 + pResult->m_iFieldY / 4 * 4;
    if ((pResult->m_iFieldX + pResult->m_iFieldY) % 2 == 0) {
        pResult->m_aiVertices[2] = pResult->m_iFieldY * 17 + pResult->m_iFieldX + 18;
        pResult->m_bOddField = false;
        pResult->m_aiVertices[1] = pResult->m_iFieldY * 17 + pResult->m_iFieldX;
        if (pResult->m_fInFieldX > pResult->m_fInFieldY) {
            pResult->m_aiVertices[0] = pResult->m_aiVertices[1] + 1;
            pResult->m_bUpperTriangle = false;
        } else {
            pResult->m_aiVertices[0] = (pResult->m_iFieldY + 1) * 17 + pResult->m_iFieldX;
            pResult->m_bUpperTriangle = true;
        }
    } else {
        pResult->m_aiVertices[1] = pResult->m_iFieldY * 17 + pResult->m_iFieldX + 1;
        pResult->m_aiVertices[2] = (pResult->m_iFieldY + 1) * 17 + pResult->m_iFieldX;
        pResult->m_bOddField = true;
        float fSum = pResult->m_fInFieldX + pResult->m_fInFieldY;
        if (fSum > FIELD_SIZE) {
            pResult->m_aiVertices[0] = pResult->m_iFieldY * 17 + pResult->m_iFieldX + 18;
            pResult->m_bUpperTriangle = true;
        } else {
            pResult->m_aiVertices[0] = pResult->m_iFieldY * 17 + pResult->m_iFieldX;
            pResult->m_bUpperTriangle = false;
        }
    }
    if ((int)pPoint->x % 128 == 0 && (int)pPoint->y % 128 == 0) {
        pResult->m_iNearestVertex = FloatToInt(iY * (17.0f / 128.0f) + iX * (1.0f / 128.0f));
    } else {
        float fNearest = 0.0f;
        int iNearest = 0;
        Point2 kPoint(pPoint->x, pPoint->y);
        for (int i = 0; i < 3; i++) {
            NiPoint3 kVertex;
            GetVertex(pResult->m_iSquare, pResult->m_aiVertices[i], &kVertex);
            Point2 kCorner(kVertex.x + kCentre.x, kVertex.y + kCentre.y);
            float fDistance = kPoint.GetDistance(kCorner);
            if (i == 0 || fDistance < fNearest) {
                fNearest = fDistance;
                iNearest = i;
            }
        }
        pResult->m_iNearestVertex = pResult->m_aiVertices[iNearest];
    }
    NiPoint3 kVertex;
    GetVertex(pResult->m_iSquare, pResult->m_iNearestVertex, &kVertex);
    float fCentreZ = kCentre.z;
    pResult->m_kNearestPosition = NiPoint3(kVertex.x + kCentre.x, kVertex.y + kCentre.y, fCentreZ + kVertex.z);
    if (bNearestVertex) return FindPoint(pResult, &pResult->m_kNearestPosition, false);
    return true;
}
