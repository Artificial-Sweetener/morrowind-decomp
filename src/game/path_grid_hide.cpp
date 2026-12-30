// Remove a path grid and its points from the scene.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/node_children.h>

// VC6 inlines this into the grid traversal below.
void PathGridNode::Hide() {   // 0x004f31a0
    if (m_pSceneNode) {
        for (unsigned int i = 0; i < NODE_CHILDREN(m_pSceneNode)->GetSize(); i++) {
            ((DetachingNode*)m_pSceneNode)->DetachChildAt(i);
        }
        m_pPathGrid->m_spSceneNode->DetachChild(m_pSceneNode);
        m_pSceneNode = 0;
    }
}

void PathGrid::Hide() {
    if (m_spSceneNode) {
        for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
            PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
            if (pPoint) pPoint->Hide();
        }
        NiNode* pRoot = g_pDataHandler->m_pWorldObjectRoot;
        pRoot->DetachChild(m_spSceneNode);
        pRoot->UpdateProperties();
        pRoot->UpdateEffects();
        pRoot->Update(0.0f, false, true);
        m_spSceneNode = 0;
    }
}
