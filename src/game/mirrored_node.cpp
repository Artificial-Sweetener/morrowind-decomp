// MirroredNode: the model of a body part, mirrored for the left side of the body.
#include <game/mirrored_node.h>
#include <game/critical_section.h>
#include <game/growing_array.h>
#include <game/ni_matrix.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <ni/NiClasses.h>
#include <ni/NiNode.h>
#include <ni/NiTMap.h>
#include <string.h>

inline NiPoint3 NiPoint3::operator+(const NiPoint3& kPt) const {   // 0x00438820 out of line
    return NiPoint3(x + kPt.x, y + kPt.y, z + kPt.z);
}

inline NiPoint3 operator*(float f, const NiPoint3& kPoint) {   // 0x00476820 out of line
    return NiPoint3(f * kPoint.x, f * kPoint.y, f * kPoint.z);
}

// NetImmerse's NiTransform. Its copy constructor is 0x00476870 out of line.
struct NodeSpace {
    NodeSpace operator*(const NodeSpace& kChild) const {
        NodeSpace kResult;
        kResult.m_fScale = m_fScale * kChild.m_fScale;
        kResult.m_kRotation = m_kRotation * kChild.m_kRotation;
        kResult.m_kPosition = m_kPosition + m_fScale * (m_kRotation * kChild.m_kPosition);
        return kResult;
    }

    NiMatrix3 m_kRotation;                              // +0x00
    NiPoint3 m_kPosition;                               // +0x24
    float m_fScale;                                     // +0x30
};

// NiAVObject's transforms, which NiAVObject.h does not declare.
struct SpaceOfNode {
    const NiPoint3& GetWorldVelocity() const { return m_pVelocities ? m_pVelocities[1] : NiPoint3::ZERO; }
    const NiPoint3& GetLocalVelocity() const { return m_pVelocities ? m_pVelocities[0] : NiPoint3::ZERO; }
    SpaceOfNode* GetParent() const { return m_pParent; }
    const NiMatrix3& GetLocalRotation() const { return *m_pLocalRotation; }
    float GetLocalScale() const { return m_fLocalScale; }
    void SetWorldVelocity(const NiPoint3& kVelocity);   // 0x006ec5f0

    char m_pad00[0x18];
    SpaceOfNode* m_pParent;                             // +0x18
    char m_pad1C[0x2C - 0x1C];
    NiMatrix3* m_pLocalRotation;                        // +0x2C
    NiPoint3 m_kLocalPosition;                          // +0x30
    float m_fLocalScale;                                // +0x3C
    NodeSpace m_kWorld;                                 // +0x40
    NiPoint3* m_pVelocities;                            // +0x74: local and world
};

void MirroredNode::UpdateWorldData() {   // 0x004762e0
    SpaceOfNode* pThis = (SpaceOfNode*)(NiAVObject*)this;
    NodeSpace kLocal;
    kLocal.m_kPosition = pThis->m_kLocalPosition;
    kLocal.m_fScale = pThis->GetLocalScale();
    kLocal.m_kRotation = pThis->GetLocalRotation() * -1.0f;
    if (pThis->GetParent()) {
        pThis->m_kWorld = pThis->GetParent()->m_kWorld * kLocal;
        const NiPoint3& kParentVelocity = pThis->GetParent()->GetWorldVelocity();
        const NiPoint3& kVelocity = pThis->GetLocalVelocity();
        pThis->SetWorldVelocity(kParentVelocity + pThis->GetParent()->m_kWorld.m_kRotation * kVelocity);
    } else {
        pThis->m_kWorld = kLocal;
        pThis->SetWorldVelocity(pThis->GetLocalVelocity());
    }
}

// What NiObject has for making copies; include/ni does not declare it. Working name.
struct CloneSource {
    virtual void VirtualSlot00();
    virtual void VirtualSlot04();
    virtual void VirtualSlot08();
    virtual void VirtualSlot0C();
    virtual void VirtualSlot10();
    virtual void VirtualSlot14();
    virtual void VirtualSlot18();
    virtual void VirtualSlot1C();
    virtual void VirtualSlot20();
    virtual void ProcessClone();                        // 0x24: once all the copies are made

    NiAVObject* Clone();                                // 0x006e9910
    void CopyMembers(NiNode* pCopy);                    // 0x006ca240: NiNode's
};

#define CLONE_SOURCE(pNode) ((CloneSource*)(NiAVObject*)(pNode))

// The copies made so far of the objects that are being copied (NiObject's): a
// NetImmerse hash map, for which NiTMap.h declares no constructor.
class CloneMap {
public:
    CloneMap() {
        m_uiHashSize = 37;
        m_uiCount = 0;
        m_ppHashTable = new NiTMapItem<NiObject*, NiObject*>*[m_uiHashSize];
        memset(m_ppHashTable, 0, m_uiHashSize * sizeof(NiTMapItem<NiObject*, NiObject*>*));
    }
    virtual ~CloneMap();
    virtual unsigned int KeyToHashIndex(NiObject* pObject);
    virtual bool IsKeysEqual(NiObject* pObject, NiObject* pOther);
    virtual void SetValue(NiTMapItem<NiObject*, NiObject*>* pItem, NiObject* pObject, NiObject* pCopy);
    virtual void ClearValue(NiTMapItem<NiObject*, NiObject*>* pItem);

    unsigned int m_uiCount;                             // +0x04
    unsigned int m_uiHashSize;                          // +0x08
    NiTMapItem<NiObject*, NiObject*>** m_ppHashTable;   // +0x0C
};

extern CloneMap* g_pCloneMap;                           // 0x007de768
extern CriticalSection g_kCloneLock;                    // 0x007de740

static inline NiNode* CastToNode(NiNode* pObject) {
    return pObject ? (((KindOfObject*)pObject)->IsKindOf(&NiNode::m_RTTI) ? pObject : 0) : 0;
}

inline void MirroredNode::CopyModel(NiNode* pModel) {
    NODE_PROPERTIES(this)->Detach(PROPERTY_STENCIL);
    CLONE_SOURCE(pModel)->CopyMembers(this);
    AttachStencil();
}

// A node gives its children and its properties, anything else becomes a child.
MirroredNode::MirroredNode(NiNode* pModel) {   // 0x00476010
    g_kCloneLock.Enter("NiObject::Clone");
    NiNode* pNode = CastToNode(pModel);
    if (pNode) {
        g_pCloneMap = new CloneMap;
        CopyModel(pNode);
        CLONE_SOURCE(pNode)->ProcessClone();
        delete g_pCloneMap;
        g_pCloneMap = 0;
    } else {
        AttachStencil();
        NiNode::AttachChild(CLONE_SOURCE(pModel)->Clone(), false);
    }
    g_kCloneLock.Leave();
}

NiObject* MirroredNode::CreateClone() {   // 0x00476490
    MirroredNode* pCopy = new MirroredNode;
    pCopy->DropStencil();
    CLONE_SOURCE(this)->CopyMembers(pCopy);
    pCopy->AttachStencil();
    return (NiObject*)(NiNode*)pCopy;
}

char* CreateViewerString(const char* pcClass);          // 0x006fcfd0: "--- class ---"

void MirroredNode::AddViewerStrings(void* pStrings) {   // 0x004766d0
    NiNode::AddViewerStrings(pStrings);
    ((GrowingArray<char*>*)pStrings)->Add(CreateViewerString(((const NodeCastRtti*)&BSMirroredNode::m_RTTI)->m_pcName));
}
