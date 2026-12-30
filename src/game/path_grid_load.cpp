// Load the points and the ordered runs of connection indices in a PGRD.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

struct PathGridPointData {
    int iX;
    int iY;
    int iZ;
    unsigned char ucFlags;
    unsigned char ucConnectionCount;
    unsigned short usUnused;
};
MW_ASSERT_SIZE(PathGridPointData, 0x10);

inline PathGridNode::PathGridNode() {
    m_iX = 0;
    m_iY = 0;
    m_iZ = 0;
    m_pPathGrid = 0;
    g_pcAnimGroupListName = "Connection List";
    m_pConnections = new IteratedList;
    m_pSceneNode = 0;
}

static inline bool OpenGrid(TES3File* pFile, PathGrid* pGrid) {
    if (!pFile || !pFile->Reopen(0, false)) return false;
    if (!pFile->SetFilePointer(pGrid->m_uiFileOffset)) {
        pFile->Close();
        return false;
    }
    if (pFile->GetFirstSubrecord() == 'DRGP') return true;
    pFile->Close();
    return false;
}

// The first edge also installs its reverse unless the pair is already present.
void PathGridNode::Link(PathGridNode* pOther, bool bReverse) {
    for (IteratedList::Node* p = m_pConnections->GetFirst(); p; p = m_pConnections->GetNext()) {
        PathGridNode** ppLink = (PathGridNode**)p->m_pData;
        if (*ppLink == pOther) return;
    }
    PathGridNode** ppSlot = new PathGridNode*;
    *ppSlot = pOther;
    m_pConnections->AddTail(ppSlot);
    if (!bReverse) pOther->Link(this, true);
}

// Passing both counts as ints keeps the running total in ESI in VC6.
static inline int CountConnections(int iTotal, int iPointCount) {
    return iTotal + iPointCount;
}

bool PathGrid::Load() {
    if (m_bIsLoaded) return true;
    if (m_uiFileOffset) {
        TES3File* pSource = GetSourceMod();
        TES3File kFile(pSource->m_szPath, pSource->m_szFileName, 0);
        kFile.CollectActiveMods2(g_pDataHandler->GetNonDynamicData()->GetGameFiles(), false);
        if (!OpenGrid(&kFile, this)) return false;

        int iConnectionCount = 0;
        for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
            PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
            if (pPoint) delete pPoint;
            m_kNodes.RemoveNode(pNode);
        }

        do {
            switch (kFile.GetNextSubrecord()) {
            case 'PRGP': {   // PGRP: coordinates and per-point counts
                PathGridPointData* pData = new PathGridPointData[m_usNodeCount];
                kFile.ReadChunkData(pData, m_usNodeCount * sizeof(PathGridPointData));
                for (int i = 0; i < m_usNodeCount; i++) {
                    PathGridNode* pPoint = new PathGridNode;
                    // VC6 loads the coordinates in reverse order before storing them.
                    int iZ = pData[i].iZ;
                    int iY = pData[i].iY;
                    int iX = pData[i].iX;
                    pPoint->m_iX = iX;
                    pPoint->m_iY = iY;
                    pPoint->m_iZ = iZ;
                    unsigned char ucLinks = pData[i].ucConnectionCount;
                    pPoint->m_ucConnectionCount = ucLinks;
                    if (pPoint) {
                        m_kNodes.AddTail(pPoint);
                        pPoint->m_pPathGrid = this;
                    }
                    iConnectionCount = CountConnections(iConnectionCount, pData[i].ucConnectionCount);
                }
                delete[] pData;
                break;
            }
            case 'CRGP': {   // PGRC: one run of indices per point
                int iIndex = 0;
                unsigned int* pIndices = new unsigned int[iConnectionCount];
                kFile.ReadChunkData(pIndices, iConnectionCount * sizeof(unsigned int));
                for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
                    PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
                    unsigned char ucCount = pPoint->m_ucConnectionCount;
                    for (int i = 0; i < ucCount; i++) {
                        IteratedList::Node* pOtherNode = m_kNodes.GetAt(pIndices[iIndex]);
                        if (pOtherNode) {
                            PathGridNode* pOther = (PathGridNode*)pOtherNode->m_pData;
                            pPoint->Link(pOther, false);
                            iIndex++;
                        }
                    }
                    // GetAt moves the cursor used by the outer traversal.
                    m_kNodes.m_pCursor = pNode;
                }
                delete[] pIndices;
                break;
            }
            }
        } while (kFile.HasNextSubrecord());
        kFile.Close();
        if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_PATH_GRID) Show();
        m_bIsLoaded = true;
        return true;
    }
    return false;
}
