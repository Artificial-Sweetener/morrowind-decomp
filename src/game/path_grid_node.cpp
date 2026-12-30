// PathGridNode: a point of a path grid, and the scene node that shows it.
#include <stdio.h>
#include <game/cell.h>
#include <game/node_children.h>
#include <game/node_properties.h>
#include <game/string_buffer.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

NiPoint3* PathGridNode::GetPosition(NiPoint3* pResult) const {   // 0x004f3120
    pResult->NiPoint3::NiPoint3((float)m_iX, (float)m_iY, (float)m_iZ);
    return pResult;
}

void PathGridNode::SetNodeName(int iIndex) {   // 0x004f3240
    if (m_pSceneNode) {
        char* pcName = g_kThreadSafeStringBuffer.Get();
        sprintf(pcName, "PGPt -%i", iIndex);
        NODE_PROPERTIES(m_pSceneNode)->SetName(pcName);
        for (int i = 0; i < 3; i++) {
            NiAVObject* pChild = NODE_CHILDREN(m_pSceneNode)->GetAt(i);
            if (pChild) NODE_PROPERTIES(pChild)->SetName(pcName);
        }
    }
}
