// Write the cell, points and connections of a path grid.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>
#include <ni/NiPoint3.h>

struct SavedPathGrid {
    int iGridX;
    int iGridY;
    short sGranularity;
    unsigned short usNodeCount;
};
MW_ASSERT_SIZE(SavedPathGrid, 0x0C);

struct SavedPathPoint {
    int iX;
    int iY;
    int iZ;
    unsigned char ucFlags;
    unsigned char ucConnections;
    unsigned short usUnused;
};
MW_ASSERT_SIZE(SavedPathPoint, 0x10);

// Keeping this definition before the writer lets VC6 inline the conversion.
NiPoint3* PathGridNode::GetPosition(NiPoint3* pResult) const {   // 0x004f3120
    pResult->NiPoint3::NiPoint3((float)m_iX, (float)m_iY, (float)m_iZ);
    return pResult;
}

static inline int FindIndex(IteratedList* pNodes, PathGridNode* pPoint) {
    if (!pNodes) return -1;
    return pNodes->IndexOf(pPoint);
}

static inline int GetPointIndex(PathGridNode* pPoint) {
    if (!pPoint->m_pPathGrid) return -1;
    return FindIndex(&pPoint->m_pPathGrid->m_kNodes, pPoint);
}

bool PathGrid::SaveRecordSpecific(TES3File* pFile) {
    if (g_pDataHandler->m_pNonDynamicData->m_cUnknownB374 && !m_kNodes.m_uiCount) return true;

    WriteFileHeader(pFile);
    SavedPathGrid kData;
    kData.sGranularity = m_sGranularity;
    kData.iGridX = m_pCell->GetExteriorGridX();
    kData.iGridY = m_pCell->GetExteriorGridY();
    kData.usNodeCount = m_kNodes.m_uiCount;
    pFile->WriteChunkData('ATAD', &kData, sizeof(kData));

    char* pcName = g_kThreadSafeStringBuffer.Get();
    *pcName = 0;
    strcpy(pcName, m_pCell->GetObjectID());
    pFile->WriteChunkData('EMAN', pcName, strlen(pcName) + 1);

    if (kData.usNodeCount) {
        SavedPathPoint* pPoints = new SavedPathPoint[kData.usNodeCount];
        // Both passes use the same node variable. This affects the order of the final loads.
        IteratedList::Node* pNode;
        int iConnections = 0;
        int iPoint = 0;
        for (pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
            PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
            unsigned int uiCount = pPoint->m_pConnections->m_uiCount;
            pPoints[iPoint].ucConnections = (unsigned char)uiCount;
            pPoints[iPoint].ucFlags = 0;
            iConnections += (unsigned char)uiCount;

            NiPoint3 kPosition;
            NiPoint3 kResult;
            kPosition = *pPoint->GetPosition(&kResult);
            pPoints[iPoint].iX = FloatToInt(kPosition.x);
            pPoints[iPoint].iY = FloatToInt(kPosition.y);
            pPoints[iPoint].iZ = FloatToInt(kPosition.z);
            iPoint++;
        }
        pFile->WriteChunkData('PRGP', pPoints, kData.usNodeCount * sizeof(SavedPathPoint));
        delete[] pPoints;

        if (iConnections) {
            unsigned int uiSize = iConnections * sizeof(int);
            int* pIndices = new int[iConnections];
            int iIndex = 0;
            for (pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
                PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
                IteratedList* pLinks = pPoint->m_pConnections;
                for (IteratedList::Node* pLink = pLinks->GetFirst(); pLink; pLink = pLinks->GetNext()) {
                    PathGridNode* pOther = *(PathGridNode**)pLink->m_pData;
                    pIndices[iIndex++] = GetPointIndex(pOther);
                    pLinks->m_pCursor = pLink;
                }
                // IndexOf moves the cursor of the target grid, which can be this grid.
                m_kNodes.m_pCursor = pNode;
            }
            pFile->WriteChunkData('CRGP', pIndices, uiSize);
            delete[] pIndices;
        }
    }

    SetSourceMod(pFile);
    pFile->EndRecord();
    return true;
}
