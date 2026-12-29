// Landscape: the height between the vertices of a field.
#include <game/cell.h>
#include <ni/NiPoint3.h>

const float FIELD_SIZE = 128.0f;
const float FIELDS_PER_UNIT = 1.0f / 128.0f;

bool Landscape::GetHeightAt(const LandPoint* pPoint, float* pfHeight) {   // 0x004cd0a0
    NiPoint3 akVertices[3];
    GetVertex(pPoint->m_iSquare, pPoint->m_aiVertices[0], &akVertices[0]);
    GetVertex(pPoint->m_iSquare, pPoint->m_aiVertices[1], &akVertices[1]);
    GetVertex(pPoint->m_iSquare, pPoint->m_aiVertices[2], &akVertices[2]);
    if (!pPoint->m_bOddField) {
        float fSlope1 = (akVertices[0].z - akVertices[1].z) * FIELDS_PER_UNIT;
        float fSlope2 = (akVertices[2].z - akVertices[0].z) * FIELDS_PER_UNIT;
        if (!pPoint->m_bUpperTriangle) {
            *pfHeight = fSlope1 * pPoint->m_fInFieldX + fSlope2 * pPoint->m_fInFieldY + akVertices[1].z;
        } else {
            *pfHeight = fSlope1 * pPoint->m_fInFieldY + fSlope2 * pPoint->m_fInFieldX + akVertices[1].z;
        }
    } else if (pPoint->m_bUpperTriangle) {
        *pfHeight = akVertices[0].z - ((FIELD_SIZE - pPoint->m_fInFieldX) * ((akVertices[0].z - akVertices[2].z) * FIELDS_PER_UNIT) + (FIELD_SIZE - pPoint->m_fInFieldY) * ((akVertices[0].z - akVertices[1].z) * FIELDS_PER_UNIT));
    } else {
        float fSlopeX = (akVertices[1].z - akVertices[0].z) * FIELDS_PER_UNIT;
        float fSlopeY = (akVertices[2].z - akVertices[0].z) * FIELDS_PER_UNIT;
        *pfHeight = fSlopeX * pPoint->m_fInFieldX + fSlopeY * pPoint->m_fInFieldY + akVertices[0].z;
    }
    return true;
}
