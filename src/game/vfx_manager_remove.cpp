// VFXManager: taking effects out of the world. An effect with a node of its own
// is detached; one that is a texture on its target is taken off the target's
// model. The Remove functions repeat that step because the original does:
// moved to an inline function, VC6 makes it a real call.
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

typedef std::list<VisualEffect*> EffectList;

static inline NiNode* CastToNode(NiNode* pObject) {
    return (NiNode*)(IsNode(pObject) ? pObject : 0);
}

// Written out at its use, the destructor's two reference drops are inlined;
// the original calls DecRefCount for them.
static inline void DeleteEffect(VisualEffect* pEffect) {
    delete pEffect;
}

static inline bool IsAboutZero(float f) {
    if (f > 0.0f) return f < 0.001f;
    return -f < 0.001f;
}

static inline NiNode* NodeCast(NiAVObject* pObject) {
    if (pObject) return (NiNode*)(((KindOfObject*)pObject)->IsKindOf(&NiNode::m_RTTI) ? pObject : 0);
    return 0;
}

static inline void TakeOffTexture(VisualEffect* pEffect) {
    NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
    if (pNode) g_pWorldController->RemoveEffectTexture(NodeCast(pNode));
}

// What VC6 inlines here depends on the size and number of the inline calls. The
// getters, clear() and it++ (not ++it) make it call list::erase, list::begin and
// IsKindOf like the original.
VFXManager::~VFXManager() {   // 0x00468190
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); it++) {
        if ((*it)->m_spNode) {
            NODE_TRANSFORM((*it)->m_spNode)->GetParent()->DetachChild((*it)->m_spNode);
            NiPointer<NiNode> spNode = (NiNode*)(*it)->m_spNode;
            if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
        } else {
            TakeOffTexture(*it);
        }
        delete *it;
    }
    m_kEffects.clear();
    NODE_TRANSFORM((NiNode*)GetRoot())->GetParent()->UpdateEffects();
}

void VFXManager::Remove(VisualEffect* pRemove) {   // 0x00468d00
    if (!pRemove) return;
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
        VisualEffect* pEffect = *it;
        if (pEffect == pRemove) {
            EffectList::iterator itRemove = it--;
            if (pEffect->m_spNode) {
                NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                NODE_TRANSFORM((*itRemove)->m_spNode)->m_pParent->DetachChild((*itRemove)->m_spNode);
            } else {
                NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
            }
            DeleteEffect(*itRemove);
            m_kEffects.erase(itRemove);
        }
    }
    g_bVfxListChanged = true;
}

void VFXManager::RemoveForReference(Reference* pReference) {   // 0x00468ea0
    if (!pReference) return;
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
        VisualEffect* pEffect = *it;
        if (pEffect->m_pTarget == pReference) {
            EffectList::iterator itRemove = it--;
            if (pEffect->m_spNode) {
                NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                NODE_TRANSFORM((*itRemove)->m_spNode)->m_pParent->DetachChild((*itRemove)->m_spNode);
            } else {
                NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
            }
            DeleteEffect(*itRemove);
            m_kEffects.erase(itRemove);
        }
    }
    g_bVfxListChanged = true;
}

void VFXManager::RemoveFromAVObject(NiAVObject* pObject) {   // 0x00469040
    if (!pObject) return;
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
        VisualEffect* pEffect = *it;
        if (pEffect->m_pTargetObject == pObject) {
            EffectList::iterator itRemove = it--;
            if (pEffect->m_spNode) {
                NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                NODE_TRANSFORM((*itRemove)->m_spNode)->m_pParent->DetachChild((*itRemove)->m_spNode);
            } else {
                NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
            }
            DeleteEffect(*itRemove);
            m_kEffects.erase(itRemove);
        }
    }
    g_bVfxListChanged = true;
}

void VFXManager::RemoveForSerialForReference(unsigned int uiSourceSerial, Reference* pReference) {   // 0x004691e0
    if (!pReference) return;
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
        VisualEffect* pEffect = *it;
        if (pEffect->m_pTarget == pReference && pEffect->m_uiSourceSerial == uiSourceSerial) {
            EffectList::iterator itRemove = it--;
            if (pEffect->m_spNode) {
                NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                NODE_TRANSFORM((*itRemove)->m_spNode)->m_pParent->DetachChild((*itRemove)->m_spNode);
            } else {
                NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
            }
            DeleteEffect(*itRemove);
            m_kEffects.erase(itRemove);
        }
    }
    g_bVfxListChanged = true;
}

void VFXManager::ResetOnNewScene() {   // 0x00469390
    for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
        VisualEffect* pEffect = *it;
        if (!IsAboutZero(pEffect->m_fMaxAge)) {
            EffectList::iterator itRemove = it--;
            if (pEffect->m_spNode) {
                NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                NODE_TRANSFORM((*itRemove)->m_spNode)->m_pParent->DetachChild((*itRemove)->m_spNode);
            } else {
                NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
            }
            DeleteEffect(*itRemove);
            m_kEffects.erase(itRemove);
        }
    }
    g_bVfxListChanged = true;
}
