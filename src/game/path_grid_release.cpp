// Release the nodes of a path grid when its cell is unloaded.
#include <game/cell.h>

// VC6 inlines the destructor into the release loop below.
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
