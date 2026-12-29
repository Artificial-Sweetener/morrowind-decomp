// Making collision tests go through a scene object and everything below it.
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_propagation.h>

void EnablePropagationOfAll(NiAVObject* pObject) {   // 0x00405680
    if (pObject) {
        pObject->SetPropagationMode(1);
        NiNode* pNode = (NiNode*)(IsNode(pObject) ? pObject : 0);
        if (pNode) {
            int iCount = NODE_CHILDREN(pNode)->GetCount();
            for (int i = 0; i < iCount; i++) SetPropagationModeOfAll(NODE_CHILDREN(pNode)->GetAt(i), 1);
        }
    }
}
