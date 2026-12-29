// VFXManager::UpdateEffects: what every visual effect does in a frame.
#include <game/affected_light.h>
#include <game/collision_vector.h>
#include <game/data_handler.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/quaternion.h>
#include <game/reference.h>
#include <game/vector3.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

typedef std::list<VisualEffect*> EffectList;

// What NiAVObject::m_pkVelocities points at.
struct NodeVelocities {
    NodeVelocities();     // 0x0046a160
    NiPoint3 m_kLocal;    // +0x00
    NiPoint3 m_kWorld;    // +0x0C
};

static inline NiNode* CastToNode(NiNode* pObject) {
    return (NiNode*)(IsNode(pObject) ? pObject : 0);
}

static inline void DeleteEffect(VisualEffect* pEffect) {
    delete pEffect;
}

static inline bool IsAboutZero(float f) {
    if (f > 0.0f) return f < 0.001f;
    return -f < 0.001f;
}

static inline void SetVelocity(NiAVObject* pNode, const NiPoint3& kVelocity) {
    if (pNode->m_pkVelocities) {
        CopyPoint(&((NodeVelocities*)pNode->m_pkVelocities)->m_kLocal, &kVelocity);
    } else if (!(*(const CollisionVector*)&kVelocity == NiPoint3::ZERO)) {
        pNode->m_pkVelocities = new NodeVelocities;
        CopyPoint(&((NodeVelocities*)pNode->m_pkVelocities)->m_kLocal, &kVelocity);
    }
}

static inline void SetPosition(NiNode* pNode, const NiPoint3& kPosition) {
    CopyPoint(&NODE_TRANSFORM(pNode)->m_kLocalPosition, &kPosition);
}

static inline NiNode* GetParent(NiAVObject* pObject) {
    return NODE_TRANSFORM(pObject)->m_pParent;
}

static inline void SetListChanged(bool bChanged) {
    g_bVfxListChanged = bChanged;
}

static inline bool IsListChanged() {
    return g_bVfxListChanged;
}

// Moves every effect to what it belongs to, plays its animation on, and then
// removes the effects that have run out.
void VFXManager::UpdateEffects(float fDeltaTime) {   // 0x004697e0
    ((AffectedLight*)g_pDataHandler->m_pSunlight)->DetachAffectedNode(GetRoot());

    // Each loop has its own iterator: VC6 lets a for's variable live on after it.
    {
        for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); ++it) {
            VisualEffect* pEffect = *it;
            float fVerticalOffset = pEffect->m_fVerticalOffset;
            if (pEffect->m_spNode) {
                if (pEffect->m_pTarget) {
                    if (pEffect->m_pTarget->m_spSceneNode) {
                        NODE_TRANSFORM(pEffect->m_spNode)->SetLocalRotation(NODE_TRANSFORM(pEffect->m_pTarget->m_spSceneNode)->GetLocalRotation());
                    } else {
                        NiNode* pNode = pEffect->m_spNode;
                        Quaternion kRotation;
                        NiMatrix3 kMatrix;
                        Quaternion* pRotation = kRotation.FromAngleAxis(pEffect->m_pTarget->m_kOrientation.z, g_kVfxUpAxis);
                        pRotation->ToRotation(kMatrix);
                        NODE_TRANSFORM(pNode)->SetLocalRotation(kMatrix);
                    }
                    NiPoint3* pPosition = &pEffect->m_pTarget->m_kPosition;
                    CollisionVector kPosition(pPosition->x, pPosition->y, pPosition->z + fVerticalOffset);
                    SetPosition(pEffect->m_spNode, kPosition);
                    SetVelocity(pEffect->m_spNode, NiPoint3::ZERO);
                } else if (pEffect->m_pTargetObject) {
                    NODE_TRANSFORM(pEffect->m_spNode)->SetLocalRotation(NODE_TRANSFORM(pEffect->m_pTargetObject)->m_kWorldRotation);
                    NiPoint3* pPosition = &NODE_TRANSFORM(pEffect->m_pTargetObject)->m_kWorldPosition;
                    CollisionVector kPosition(pPosition->x, pPosition->y, pPosition->z + fVerticalOffset);
                    SetPosition(pEffect->m_spNode, kPosition);
                    SetVelocity(pEffect->m_spNode, NiPoint3::ZERO);
                }
            }
            pEffect->m_fAge += fDeltaTime;
            pEffect->m_fKeyTime += fDeltaTime;
            if (pEffect->m_fKeyTime > pEffect->m_fEndKeyTime) pEffect->m_fKeyTime = pEffect->m_fEndKeyTime;
            if (pEffect->m_spNode) pEffect->m_spNode->Update(pEffect->m_fKeyTime, true, true);
            if (pEffect->m_fKeyTime >= pEffect->m_fEndKeyTime) pEffect->m_fKeyTime = pEffect->m_fBeginKeyTime;
            if (!IsAboutZero(pEffect->m_fMaxAge) && pEffect->m_fAge > pEffect->m_fMaxAge) (*it)->m_bExpired = true;
        }
    }
    {
        for (EffectList::iterator it = m_kEffects.begin(); it != m_kEffects.end(); it++) {
            VisualEffect* pEffect = *it;
            if (pEffect->m_bExpired == true) {
                EffectList::iterator itRemove = it--;
                if (pEffect->m_spNode) {
                    NiPointer<NiNode> spNode = (NiNode*)pEffect->m_spNode;
                    if (spNode) NODE_PROPERTIES(spNode)->m_kProperties.RemoveAll();
                    GetRoot()->DetachChild(pEffect->m_spNode);
                    pEffect->m_spNode = 0;
                    pEffect->m_pEffectObject->ReleaseClone(0);
                } else {
                    NiNode* pNode = pEffect->GetTarget()->m_spSceneNode;
                    if (pNode) g_pWorldController->RemoveEffectTexture(CastToNode(pNode));
                }
                DeleteEffect(pEffect);
                m_kEffects.erase(itRemove);
                SetListChanged(true);
            }
        }
    }

    if (IsListChanged() == true) {
        SetListChanged(false);
        GetParent(GetRoot())->UpdateEffects();
    }
}
