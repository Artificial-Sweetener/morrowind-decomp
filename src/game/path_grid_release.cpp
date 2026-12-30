// Read a grid header and release its points when the cell is unloaded.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/tes3_file.h>

struct PathGridHeader {
    int iGridX;
    int iGridY;
    short sGranularity;
    unsigned short usNodeCount;
};
MW_ASSERT_SIZE(PathGridHeader, 0x0C);

struct OldPathGridHeader {
    int iGridX;
    int iGridY;
    char szCellName[32];
    short sGranularity;
    unsigned short usNodeCount;
};
MW_ASSERT_SIZE(OldPathGridHeader, 0x2C);

// VC6 inlines this destructor into both loops that remove points.
PathGridNode::~PathGridNode() {   // 0x004f30c0
    for (IteratedList::Node* pNode = m_pConnections->GetFirst(); pNode; pNode = m_pConnections->GetNext()) {
        delete pNode->m_pData;
        m_pConnections->RemoveNode(pNode);
    }
    delete m_pConnections;
    m_pConnections = 0;
    Hide();
}

void PathGrid::ReleaseNodes(bool bForce) {
    // A grid without a source file can only be released explicitly.
    if (bForce || GetSourceMod()) {
        Hide();
        for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
            PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
            if (pPoint) delete pPoint;
            m_kNodes.RemoveNode(pNode);
        }
        m_bIsLoaded = false;
    }
}

bool PathGrid::LoadObjectSpecific(TES3File* pFile) {
    if (pFile->GetFirstSubrecord() != 'DRGP') return false;
    SetSourceMod(pFile);
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiFileOffset = pFile->m_uiFileOffsetNextForm;
    m_usNodeCount = 0;

    if (pFile->GetFlag08() || g_pDataHandler->m_pNonDynamicData->m_cUnknownB374) {
        for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
            PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
            if (pPoint) delete pPoint;
            m_kNodes.RemoveNode(pNode);
        }
    }

    do {
        if (pFile->GetNextSubrecord() == 'ATAD') {
            // The old DATA layout stores the cell name before the two short fields.
            if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(OldPathGridHeader)) {
                OldPathGridHeader kOld;
                pFile->ReadChunkData(&kOld, sizeof(kOld));
                m_sGranularity = kOld.sGranularity;
                m_usNodeCount = kOld.usNodeCount;
            } else {
                PathGridHeader kData;
                pFile->ReadChunkData(&kData, sizeof(kData));
                m_sGranularity = kData.sGranularity;
                m_usNodeCount = kData.usNodeCount;
            }
        }
    } while (pFile->HasNextSubrecord());
    return true;
}
