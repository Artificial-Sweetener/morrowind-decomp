// The shadows of models: the manager, the shadow of one model and the volume
// of one of its meshes. They were one file, as they are inlined in each other.
#include <game/body_part_nodes.h>
#include <game/iterated_list.h>
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_properties.h>
#include <game/node_skin.h>
#include <game/node_transform.h>
#include <game/render_properties.h>
#include <game/shadow_manager.h>
#include <game/tri_shape.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>

extern bool g_bUnknown7C5618;     // 0x007c5618: off during the update
extern bool g_bUpdatingShadows;   // 0x007c7974: working name

struct NamedObject {
    const char* GetName();              // 0x006ea1b0
};

static inline NiNode* ParentOf(NiAVObject* pObject) {
    return NODE_TRANSFORM(pObject)->GetParent();
}

// Whether an object is of just this class.
static inline bool IsExactly(const NiAVObject* pObject, const NiRTTI* pKind) {
    return pObject->GetRTTI() == pKind;
}

void ShadowManager::Remove(NiNode* pCaster) {   // 0x00434f60
    if (pCaster) {
        ShadowEntry* pShadow = Find(pCaster);
        if (pShadow) {
            m_pShadows->RemoveData(pShadow);
            delete pShadow;
        }
    } else if (m_pShadows->m_uiCount > 0) {
        // Original bug: the node is read, and the list walked on, after the
        // node was removed.
        for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) {
            m_pShadows->RemoveNode(p);
            ShadowEntry* pShadow = (ShadowEntry*)p->m_pData;
            delete pShadow;
        }
    }
}

void ShadowManager::UpdateCaster(NiNode* pCaster) {   // 0x00434fe0
    if (m_pShadows) {
        for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) ((ShadowEntry*)p->m_pData)->UpdateNode(pCaster);
    }
}

ShadowEntry* ShadowManager::Find(NiNode* pCaster) {   // 0x00435020
    for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) {
        ShadowEntry* pShadow = (ShadowEntry*)p->m_pData;
        if (pShadow) {
            bool bFound = pShadow->GetCaster().m_pObject == pCaster;
            if (bFound) return (ShadowEntry*)p->m_pData;
        }
    }
    return 0;
}

void ShadowManager::Unmark() {   // 0x004350a0
    for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) {
        ShadowEntry* pShadow = (ShadowEntry*)p->m_pData;
        if (pShadow) {
            pShadow->m_bMarked = false;
            ((ShadowEntry*)p->m_pData)->MarkVolumes(false);
        }
    }
    UpdateShadows(m_iUnknown10, g_pWorldController->m_pWeatherController->m_spSkyLight, 0);
    m_bRefresh = false;
}

void ShadowManager::SetUseRealtimeShadows(bool bUse) {
    if (m_pShadows) {
        if (!bUse) {
            if (m_bUseRealtimeShadows) {
                for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) ((ShadowEntry*)p->m_pData)->m_bEnabled = false;
            }
        } else if (!m_bUseRealtimeShadows) {
            for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) ((ShadowEntry*)p->m_pData)->m_bEnabled = true;
        }
    }
    m_bUseRealtimeShadows = bUse;
}

ShadowVolume::ShadowVolume(NiNode* pNode, NiAVObject* pSource, NiNode* pParent, int iUnknown) {   // 0x00436170
    m_bMarked = true;
    m_bOwnsBuffers = false;
    m_pNode = pNode;
    m_pShape = 0;
    m_pusSilhouetteEdges = 0;
    m_pUnknown4C = new IteratedList;
    m_pucFacingTriangles = 0;
    SetSource(pSource, pParent, 0, 0);
    m_iUnknown20 = iUnknown;
    m_bMirrored = false;
}

ShadowVolume::~ShadowVolume() {   // 0x00436220
    if (m_pShape) {
        m_pParent->DetachChild(m_pShape);
        m_pShape = 0;
    }
    if (m_pucFacingTriangles) operator delete(m_pucFacingTriangles);
    if (m_pUnknown4C) {
        m_pUnknown4C->RemoveAll();
        delete m_pUnknown4C;
    }
    Reset(false);
}

void ShadowVolume::Reset(bool bKeep) {   // 0x00436500
    m_spSource = 0;
    m_pusSourceIndices = 0;
    if (m_bOwnsBuffers && !bKeep) {
        delete m_pSourceVertices;
        m_pSourceVertices = 0;
        delete m_pcUnknown48;
        m_pcUnknown48 = 0;
    } else if (!m_bOwnsBuffers) {
        m_pSourceVertices = 0;
        m_pcUnknown48 = 0;
    }
    if (m_pusSilhouetteEdges && !bKeep) {
        delete m_pusSilhouetteEdges;
        m_pusSilhouetteEdges = 0;
    }
    m_pShape = 0;
    m_pParent = 0;
    m_sUnknown30 = 0;
    m_usTriangles = 0;
}

// Room for eight triangles' worth of vertices and nine triangles for each one
// of the source. The volume hides behind other things but hides none itself.
void ShadowVolume::CreateMesh(int iUnknown) {
    if (!m_pShape) {
        NiPoint3* pVertices = new NiPoint3[m_usTriangles * 24 + 1];
        unsigned short* pusTriangles = new unsigned short[m_usTriangles * 27 + 1];
        m_pShape = new TriShape(m_usTriangles * 24, pVertices, 0, 0, 0, m_usTriangles * 9, pusTriangles, 0);
        NODE_PROPERTIES(m_pShape)->SetName(((NamedObject*)(NiAVObject*)m_spSource)->GetName());
        m_pParent->AttachChild(m_pShape, true);
        m_pShape->SetPropagationMode(0);
        ZBufferProperty* pZBuffer = new ZBufferProperty;
        pZBuffer->SetTesting(true);
        pZBuffer->SetWriting(false);
        NodeProperties* pShapeProperties = NODE_PROPERTIES(m_pShape);
        pShapeProperties->m_kProperties.Add(pZBuffer);
        m_pShape->UpdateProperties();
    }
    FillMesh(iUnknown);
}

ShadowEntry::~ShadowEntry() {   // 0x00438370
    for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) RemoveVolume((ShadowVolume*)p->m_pData);
    m_pVolumes->RemoveAll();
    delete m_pVolumes;
    ParentOf(m_spUnknown1C)->DetachChild(m_spUnknown1C);
    m_spUnknown1C = 0;
    ParentOf(GetRoot())->DetachChild(GetRoot());
}

void ShadowEntry::AddVolumes(NiNode* pNode, NiNode* pParent, NiNode* pPart, bool bUpdate) {   // 0x004384d0
    if (!bUpdate) {
        NiNode* pOther = NextNode(true);
        while (pOther != pNode && pOther) pOther = NextNode(false);
        if (pOther == pNode) {
            for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
                ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
                if (pVolume && pVolume->m_pNode == pNode) pVolume->m_bMarked = true;
            }
            return;
        }
    } else {
        for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
            ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
            if (pVolume && pVolume->m_pNode == pNode) pVolume->m_bMarked = false;
        }
    }
    if (!pParent) pParent = m_pRoot;
    if (!pPart) pPart = pNode;
    unsigned int i = 0;
    int iLeft = NODE_CHILDREN(pNode)->GetCount();
    NiAVObject* pChild = NODE_CHILDREN(pNode)->GetAt(0);
    while (iLeft > 0 && !pNode->GetAppCulled()) {
        if (pChild) {
            if (IsKindOf(pChild, &NiTriBasedGeom::m_RTTI)) {
                AddVolume(pChild, pParent, pPart);
            } else if (IsKindOf(pChild, &NiAVObject::m_RTTI)) {
                NiNode* pChildNode = (NiNode*)(IsNode(pChild) ? pChild : 0);
                if (pChildNode) AddVolumes(pChildNode, pParent, pPart, false);
            }
            iLeft--;
        }
        i++;
        pChild = NODE_CHILDREN(pNode)->GetAt(i);
    }
}

static inline bool IsMirroredNode(NiAVObject* pObject) {
    if (pObject) return IsExactly(pObject, &BSMirroredNode::m_RTTI);
    return false;
}

// The shapes made for casting a shadow count, or else all the others that are
// not particles.
void ShadowEntry::AddVolume(NiAVObject* pSource, NiNode* pParent, NiNode* pPart) {   // 0x00438670
    if (!g_pWorldController->m_pShadowManager->m_bUnknown00) {
        if (!((SceneObjectFlags*)pSource)->IsShadow()) return;
    } else {
        if (((SceneObjectFlags*)pSource)->IsShadow()) return;
        if (pSource) {
            if (IsExactly(pSource, &NiBSParticleNode::m_RTTI)) return;
            if (IsExactly(pSource, &NiBSAnimationNode::m_RTTI)) return;
            if (IsKindOf(pSource, &NiParticles::m_RTTI)) return;
        }
    }
    if (FindVolumeOf(pSource)) {
        ((ShadowVolume*)FindVolumeOf(pSource)->m_pData)->m_bMarked = true;
        return;
    }
    ShadowVolume* pVolume = new ShadowVolume(pPart, pSource, pParent, 0);
    if (!((SkinnedShape*)pSource)->GetSkin()) pVolume->m_iUnknown20 = 1;
    else pVolume->m_iUnknown20 = 2;
    m_pVolumes->AddTail(pVolume);
    NiNode* pSourceParent = ParentOf(pSource);
    if ((pSourceParent && IsExactly(pSourceParent, &BSMirroredNode::m_RTTI)) || IsMirroredNode(pSource)) pVolume->m_bMirrored = true;
}

void ShadowEntry::UpdateNode(NiNode* pNode) {   // 0x00438df0
    g_bUpdatingShadows = true;
    bool bFound = false;
    IteratedList::Node* p;
    for (p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
        if (bFound) break;
        ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
        if (pVolume && pVolume->m_pNode == pNode) {
            pVolume->m_bMarked = false;
            bFound = true;
        }
    }
    if (!bFound) {
        g_bUpdatingShadows = false;
        return;
    }
    AddVolumes(pNode, 0, 0, true);
    for (p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
        ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
        if (pVolume && !pVolume->m_bMarked) RemoveVolume(pVolume);
    }
    g_bUpdatingShadows = false;
}

void ShadowEntry::MarkVolumes(bool bMarked) {   // 0x00438ed0
    for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
        ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
        if (pVolume) pVolume->m_bMarked = bMarked;
    }
}

IteratedList::Node* ShadowEntry::FindVolume(ShadowVolume* pVolume) {   // 0x00438f00
    for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
        if (p->m_pData && p->m_pData == pVolume) return p;
    }
    return 0;
}

NiNode* ShadowEntry::NextNode(bool bRestart) {   // 0x00438f40
    NiNode* pNode;
    if (bRestart) {
        m_pNextNode = m_pVolumes->GetFirst();
        pNode = 0;
    } else {
        m_pVolumes->m_pCursor = m_pNextNode;
        if (!m_pNextNode) return 0;
        pNode = ((ShadowVolume*)m_pNextNode->m_pData)->m_pNode;
        m_pNextNode = m_pVolumes->GetNext();
    }
    while (m_pNextNode) {
        if (((ShadowVolume*)m_pNextNode->m_pData)->m_pNode != pNode) return ((ShadowVolume*)m_pNextNode->m_pData)->m_pNode;
        m_pNextNode = m_pVolumes->GetNext();
    }
    m_pNextNode = 0;
    return 0;
}

static inline void RefreshShadows(ShadowManager* pManager) {
    pManager->Unmark();
    pManager->m_usFrames -= pManager->m_usUpdateFrames;
}

static inline void ClearOldParent(ShadowVolume* pVolume) {
    pVolume->m_spOldParent = 0;
}

// Keep MarkVolumes and the nested old-parent release out of line in Update.
#pragma inline_depth(2)
void ShadowManager::Update() {   // 0x00435110
    m_usFrames++;
    if ((!g_pWorldController->m_bFlagMenuMode && m_usFrames >= m_usUpdateFrames) || m_bRefresh) {
        RefreshShadows(this);
    }
    g_bUnknown7C5618 = false;
    for (IteratedList::Node* p = m_pShadows->GetFirst(); p; p = m_pShadows->GetNext()) {
        ShadowEntry* pShadow = (ShadowEntry*)p->m_pData;
        NiNode* pNode = pShadow->NextNode(true);
        while (pNode) {
            ShadowVolume* pVolume = pShadow->FindVolumeAt(pNode);
            if (!pVolume->m_bMarked) {
                ClearOldParent(pVolume);
                pNode = pShadow->NextNode(false);
                continue;
            }
            NiNode* pParent = ParentOf(pNode);
            if (pParent != m_pUnknown68) {
                pVolume->m_spOldParent = pParent;
                m_pUnknown68->AttachChild(pNode, true);
            }
            pNode = pShadow->NextNode(false);
        }
    }
    m_pUnknown68->UpdateWorldBound();
    g_bUnknown7C5618 = true;
}
