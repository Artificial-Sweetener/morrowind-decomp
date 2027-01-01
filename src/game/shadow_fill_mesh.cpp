// Builds the mesh of a shadow volume: its silhouette sides, its near cap and its far cap.
#include <math.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/ni_matrix.h>
#include <game/node_cast.h>
#include <game/node_skin.h>
#include <game/reference.h>
#include <game/shadow_manager.h>
#include <game/tri_shape.h>
#include <ni/NiClasses.h>

class ReferenceSceneNode;
Reference* GetNodeReference(ReferenceSceneNode* pNode);

namespace {

inline NiPoint3 Sum(const NiPoint3& kA, const NiPoint3& kB) {
    return NiPoint3(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
}

inline NiPoint3 Scaled(const NiPoint3& kA, float f) {
    return NiPoint3(kA.x * f, kA.y * f, kA.z * f);
}

inline NiPoint3 ScaledBy(float f, const NiPoint3& kA) {
    return NiPoint3(f * kA.x, f * kA.y, f * kA.z);
}

// Working name: the light direction with the float maths this file inlines.
struct Direction : public NiPoint3 {
    Direction() {}
    Direction(const NiPoint3& k) { x = k.x; y = k.y; z = k.z; }
    void operator=(const NiPoint3& k) { x = k.x; y = k.y; z = k.z; }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    void Scale(float f) {
        x *= f;
        y *= f;
        z *= f;
    }
    void Unitize() {
        float fLength = (float)GetLength();
        if (fLength > 1e-06f) {
            float fInverse = 1.0f / fLength;
            Scale(fInverse);
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
};

}   // namespace

// Every quad and triangle gets vertices of its own. The mirrored volume uses the opposite winding.
void ShadowVolume::FillMesh(int) {   // 0x00436f80
    NiPoint3* pVertices = m_pShape->m_pData->m_pVertices;
    unsigned short* pusIndices = m_pShape->m_pData->GetIndices();
    float fLength = 1024.0f;
    memset(pVertices, 0, m_usTriangles * 24 * sizeof(NiPoint3) + 1);
    memset(pusIndices, 0, m_usTriangles * 27 * sizeof(unsigned short) + 1);

    unsigned short us;
    unsigned short usFirst;
    unsigned short usVertices = 0;
    unsigned short usIndices = 0;
    if (g_pDataHandler->m_pCurrentInteriorCell) fLength = 512.0f;
    NiPoint3 kOffset = ScaledBy(fLength, m_kLightDirection);
    Direction kDirection = kOffset;
    // The sides: each silhouette edge pulled out along the light.
    if (!m_bMirrored) {
        for (us = 0; us < m_uiSilhouetteEdges; us++) {
            NiPoint3 kA;
            NiPoint3 kB;
            kA = m_pSourceVertices[m_pusSilhouetteEdges[us * 2]];
            kB = m_pSourceVertices[m_pusSilhouetteEdges[us * 2 + 1]];
            usFirst = usVertices;
            pVertices[usVertices++] = kB;
            pVertices[usVertices++] = kA;
            pVertices[usVertices++] = Sum(kA, kOffset);
            pVertices[usVertices++] = Sum(kB, kOffset);
            pusIndices[usIndices++] = usFirst + 2;
            pusIndices[usIndices++] = usFirst + 1;
            pusIndices[usIndices++] = usFirst + 3;
            pusIndices[usIndices++] = usFirst + 3;
            pusIndices[usIndices++] = usFirst + 1;
            pusIndices[usIndices++] = usFirst;
        }
    } else {
        for (us = 0; us < m_uiSilhouetteEdges; us++) {
            NiPoint3 kA;
            NiPoint3 kB;
            kA = m_pSourceVertices[m_pusSilhouetteEdges[us * 2]];
            kB = m_pSourceVertices[m_pusSilhouetteEdges[us * 2 + 1]];
            usFirst = usVertices;
            pVertices[usVertices++] = kA;
            pVertices[usVertices++] = kB;
            pVertices[usVertices++] = Sum(kB, kOffset);
            pVertices[usVertices++] = Sum(kA, kOffset);
            pusIndices[usIndices++] = usFirst + 2;
            pusIndices[usIndices++] = usFirst + 1;
            pusIndices[usIndices++] = usFirst + 3;
            pusIndices[usIndices++] = usFirst + 3;
            pusIndices[usIndices++] = usFirst + 1;
            pusIndices[usIndices++] = usFirst;
        }
    }
    // The caps: each source face that closes the volume, in place and at the far end.
    int iTriangles = m_usTriangles;
    if (!m_bTriangleStrips) {
        if (!m_bMirrored) {
            for (us = 0; us < iTriangles; us++) {
                if (m_pucFacingTriangles[us]) {
                    int iBase = us * 3;
                    usFirst = usVertices;
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase]];
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase + 1]];
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase + 2]];
                    pusIndices[usIndices++] = usFirst + 2;
                    pusIndices[usIndices++] = usFirst + 1;
                    pusIndices[usIndices++] = usFirst;
                    usFirst = usVertices;
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase]]);
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase + 1]]);
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase + 2]]);
                    pusIndices[usIndices++] = usFirst;
                    pusIndices[usIndices++] = usFirst + 1;
                    pusIndices[usIndices++] = usFirst + 2;
                }
            }
        } else {
            for (us = 0; us < iTriangles; us++) {
                if (m_pucFacingTriangles[us]) {
                    int iBase = us * 3;
                    usFirst = usVertices;
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase]];
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase + 1]];
                    pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iBase + 2]];
                    pusIndices[usIndices++] = usFirst;
                    pusIndices[usIndices++] = usFirst + 1;
                    pusIndices[usIndices++] = usFirst + 2;
                    usFirst = usVertices;
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase]]);
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase + 1]]);
                    pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iBase + 2]]);
                    pusIndices[usIndices++] = usFirst + 2;
                    pusIndices[usIndices++] = usFirst + 1;
                    pusIndices[usIndices++] = usFirst;
                }
            }
        }
    } else {
        TriShapeData* pSourceData = ((TriShape*)m_spSource.m_pObject)->m_pData;
        NiPointer<TriStripsData> spStrips(pSourceData
            ? (IsKindOf(pSourceData, &NiTriStripsData::m_RTTI) ? (TriStripsData*)pSourceData : 0)
            : 0);
        int iSource = 0;
        const unsigned short* pusLengths = spStrips->m_pusStripLengths;
        if (!m_bMirrored) {
            for (int i = 0; i < spStrips->m_usStrips; i++) {
                for (us = 0; us < pusLengths[i] - 2; us++) {
                    if (m_pucFacingTriangles[iSource + us]) {
                        int iFace = iSource + us;
                        usFirst = usVertices;
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace]];
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace + 1]];
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace + 2]];
                        if (us % 2 == 0) {
                            pusIndices[usIndices++] = usFirst + 2;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst;
                        } else {
                            pusIndices[usIndices++] = usFirst;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst + 2;
                        }
                        usFirst = usVertices;
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace]]);
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace + 1]]);
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace + 2]]);
                        if (us % 2 == 0) {
                            pusIndices[usIndices++] = usFirst;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst + 2;
                        } else {
                            pusIndices[usIndices++] = usFirst + 2;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst;
                        }
                    }
                }
                iSource += pusLengths[i];
            }
        } else {
            for (int i = 0; i < spStrips->m_usStrips; i++) {
                for (us = 0; us < pusLengths[i] - 2; us++) {
                    if (m_pucFacingTriangles[iSource + us]) {
                        int iFace = iSource + us;
                        usFirst = usVertices;
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace]];
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace + 1]];
                        pVertices[usVertices++] = m_pSourceVertices[m_pusSourceIndices[iFace + 2]];
                        if (us % 2 == 0) {
                            pusIndices[usIndices++] = usFirst;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst + 2;
                        } else {
                            pusIndices[usIndices++] = usFirst + 2;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst;
                        }
                        usFirst = usVertices;
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace]]);
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace + 1]]);
                        pVertices[usVertices++] = Sum(kOffset, m_pSourceVertices[m_pusSourceIndices[iFace + 2]]);
                        if (us % 2 == 0) {
                            pusIndices[usIndices++] = usFirst + 2;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst;
                        } else {
                            pusIndices[usIndices++] = usFirst;
                            pusIndices[usIndices++] = usFirst + 1;
                            pusIndices[usIndices++] = usFirst + 2;
                        }
                    }
                }
                iSource += pusLengths[i];
            }
        }
    }

    m_pShape->m_pData->SetActiveVertexCount(usVertices);
    m_pShape->m_pData->SetActiveTriangleCount(usIndices / 3);

    NiMatrix3 kRotation(g_kIdentityMatrix);
    Reference* pReference = GetNodeReference((ReferenceSceneNode*)m_pNode);
    if (((SkinnedShape*)m_spSource.m_pObject)->GetSkin() && pReference) {
        kRotation = pReference->GetAdjustedRotation(kRotation, false);
        kDirection = kRotation.Inverse() * m_kLightDirection;
        kDirection.Unitize();
        kDirection.Scale(fLength);
    }
    WorldBound& kBound = m_pShape->m_pData->m_kBound;
    kBound.m_kCenter = Scaled(kDirection, 0.5f);
    kBound.m_fRadius = (float)kDirection.GetLength() * 0.5f;
    m_pShape->m_pData->MarkChanged();
}
