// Setting the propagation mode of a scene object and everything below it.
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_propagation.h>

void SetPropagationModeOfAll(NiAVObject* pObject, int iMode) {   // 0x00405600
    if (pObject) pObject->SetPropagationMode(iMode);
    NiNode* pNode = AsNode(pObject);
    if (pNode) {
        int iCount = NODE_CHILDREN(pNode)->GetCount();
        for (int i = 0; i < iCount; i++) SetPropagationModeOfAll(NODE_CHILDREN(pNode)->GetAt(i), iMode);
    }
}
