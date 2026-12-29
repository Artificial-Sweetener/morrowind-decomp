// Landscape: taking the land out of the scene.
#include <ni/NiNode.h>
#include <game/cell.h>
#include <game/node_cast.h>
#include <game/node_transform.h>

bool Landscape::ReleaseSceneNode() {   // 0x004cb4d0
    m_uiDataFlags &= 0xFFFFFC07;
    m_apSquareNodes = 0;
    m_apVertices = 0;
    m_apColors = 0;
    m_apNormals = 0;
    if (m_spSceneNode) {
        NiNode* pNode = AsNode(m_spSceneNode);
        if (m_spBorders) {
            pNode->DetachChild(m_spBorders);
            m_spBorders = 0;
        }
        if (pNode && NODE_TRANSFORM(pNode)->GetParent()) NODE_TRANSFORM(pNode)->GetParent()->DetachChild(pNode);
    }
    m_spSceneNode = 0;
    return true;
}
