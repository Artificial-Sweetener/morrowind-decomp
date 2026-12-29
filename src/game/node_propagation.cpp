// Setting the propagation mode of a scene object and everything below it.
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_propagation.h>

// NOT MATCHING YET (0x00405600): 118 bytes of 120. The original tests the cast
// node twice before the loop; here the second test is dropped. Tried: the cast in
// a helper, AsNode, an early return, and the loop in a helper.
void SetPropagationModeOfAll(NiAVObject* pObject, int iMode) {   // 0x00405600
    if (pObject) {
        pObject->SetPropagationMode(iMode);
        NiNode* pNode = (NiNode*)(IsNode(pObject) ? pObject : 0);
        if (pNode) {
            int iCount = NODE_CHILDREN(pNode)->GetCount();
            for (int i = 0; i < iCount; i++) SetPropagationModeOfAll(NODE_CHILDREN(pNode)->GetAt(i), iMode);
        }
    }
}
