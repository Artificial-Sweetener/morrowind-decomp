// Finds the reference a scene-graph node belongs to.
#include <string.h>
#include <game/reference.h>
#include <game/object_type.h>
#include <game/reference_extra_data.h>

// A scene node with the members used here, which ni/ does not lay out yet.
class ReferenceSceneNode {
public:
    ReferenceExtraData* GetFirstExtraData();   // 0x004eee40 (folded)
    const char* GetName();                     // 0x006ea1b0

    char m_pad00[0x18];
    ReferenceSceneNode* m_pParent;    // +0x18
};

// The reference of the nearest node that has one, looking up from pNode. What
// hangs from a weapon bone does not count, and ammunition gives the reference
// that carries it when there is one. Working name.
Reference* __cdecl GetNodeReference(ReferenceSceneNode* pNode) {
    Reference* pResult = 0;
    for (; pNode; pNode = pNode->m_pParent) {
        ReferenceExtraData* pData;
        for (pData = pNode->GetFirstExtraData(); pData; pData = pData->m_pNext) {
            if (pData->IsKindOf(&TES3ObjectExtraData::m_RTTI)) {
                if (!pNode->m_pParent || !pNode->m_pParent->GetName() || _stricmp(pNode->m_pParent->GetName(), "Weapon Bone")) break;
            }
        }
        if (pData) {
            Reference* pReference = pData->m_pReference;
            if (pReference && pReference->m_pBaseObject && pReference->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_AMMO) {
                pNode = pNode->m_pParent;
                pResult = GetNodeReference(pNode);
            }
            if (!pResult) pResult = pReference;
            break;
        }
    }
    return pResult;
}
