// Test a light's range and link it to a scene node.
#include <math.h>
#include <game/data_handler.h>
#include <game/node_cast.h>
#include <game/node_effects.h>
#include <game/node_transform.h>
#include <game/point3.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiPointLight.h>

struct LightBound {
    Point3 m_kCenter;
    float m_fRadius;
    ~LightBound();                       // 0x006e9a00
};

struct LightFlags {
    char m_pad00[0x14];
    unsigned short m_usFlags;
    void SetFlag(bool bSet, unsigned char ucBit);   // 0x00405960
};

struct AffectedNodeLink {
    AffectedNodeLink(NiNode* pNode) : m_pNode(pNode), m_pNext(0) {}
    NiNode* m_pNode;
    AffectedNodeLink* m_pNext;
};

struct LightEffectLink : public DynamicEffectLink {
    LightEffectLink(NiDynamicEffect* pEffect) {
        m_pEffect = pEffect;
        m_pNext = 0;
    }
};

struct LightAffectedNodes {
    char m_pad00[0xA0];
    AffectedNodeLink m_kNodes;
};

bool TestLightRange(NiAVObject* pObject, const NiPoint3& kPosition, float* pfRadius);   // 0x004d19c0

static inline void PrependAffectedNode(NiLight* pLight, NiNode* pNode) {
    AffectedNodeLink& kHead = ((LightAffectedNodes*)pLight)->m_kNodes;
    if (kHead.m_pNode) {
        AffectedNodeLink* pLink = new AffectedNodeLink(kHead.m_pNode);
        pLink->m_pNext = kHead.m_pNext;
        kHead.m_pNext = pLink;
        kHead.m_pNode = pNode;
    } else {
        kHead.m_pNode = pNode;
    }
}

static inline void InsertLight(DynamicEffectLink* pPrevious, NiLight* pLight) {
    if (pPrevious->m_pEffect) {
        DynamicEffectLink* pLink = new LightEffectLink(pLight);
        pLink->m_pNext = pPrevious->m_pNext;
        pPrevious->m_pNext = pLink;
    } else {
        pPrevious->m_pEffect = pLight;
    }
}

static inline void PrependLight(NiNode* pNode, NiLight* pLight) {
    DynamicEffectLink& kHead = ((NodeEffects*)pNode)->m_kEffects;
    if (kHead.m_pEffect) {
        DynamicEffectLink* pLink = new LightEffectLink(kHead.m_pEffect);
        pLink->m_pNext = kHead.m_pNext;
        kHead.m_pNext = pLink;
        kHead.m_pEffect = pLight;
    } else {
        kHead.m_pEffect = pLight;
    }
}

static inline void SetLightRadiusColor(NiLight* pLight, float fRadius) {
    *(PointArgument*)&pLight->m_kSpecular = Point3(fRadius, fRadius, fRadius);
}

static inline bool IsHighPriorityLight(const LightFlags* pLight) { return (pLight->m_usFlags >> 3) & 1; }

void AttachLightToNodes(NiLight* pLight, NiNode* pNode, int iRadius, unsigned char, int iRangeOnly, int iPriority) {   // 0x004d2f40
    if (!pNode || !pLight) return;
    if (g_pWorldController->m_pMenuController
        && (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_LIGHTING_UPDATE_DISABLED)) return;

    LightBound kBound = *(LightBound*)pNode->GetWorldBound();
    const NiPoint3& kPosition = NODE_TRANSFORM(pLight)->m_kWorldPosition;
    Point3 kDelta(kPosition.x - kBound.m_kCenter.x, kPosition.y - kBound.m_kCenter.y, kPosition.z - kBound.m_kCenter.z);
    float fDistance = sqrt(kDelta.x * kDelta.x + kDelta.z * kDelta.z + kDelta.y * kDelta.y);
    ((LightFlags*)pLight)->SetFlag(*(bool*)&iPriority, 3);
    float fRadius = (float)(unsigned int)iRadius;
    SetLightRadiusColor(pLight, (float)(unsigned int)iRadius);
    pLight->m_uiRevisionID++;

    // Reuse the range option slot after its byte has been read.
    float& fTestRadius = reinterpret_cast<float&>(iRangeOnly);
    if (!g_pDataHandler->m_pCurrentInteriorCell && (unsigned char)iRangeOnly) {
        if (fDistance - kBound.m_fRadius > 0.0f) return;
    } else {
        fTestRadius = fRadius;
        const bool bInRange = TestLightRange(pNode, kPosition, &fTestRadius);
        if (!bInRange) return;
    }

    DynamicEffectLink* pLink = &((NodeEffects*)pNode)->m_kEffects;
    DynamicEffectLink* pPrevious = 0;
    if (pLink) {
        while (pLink) {
            NiDynamicEffect* pEffect = pLink->m_pEffect;
            fTestRadius = sqrt(kDelta.x * kDelta.x + kDelta.z * kDelta.z + kDelta.y * kDelta.y) - fRadius - kBound.m_fRadius;
            if (pEffect && IsKindOf(pEffect, &NiPointLight::m_RTTI)) {
                if (pEffect == pLight) return;
                NiLight* pOther = (NiLight*)pEffect;
                float fOtherScore = pOther->m_kSpecular.r;
                if ((unsigned char)iPriority && !IsHighPriorityLight((LightFlags*)pOther)) {
                    fOtherScore = fTestRadius + 1.0f;
                } else {
                    const NiPoint3& kOtherPosition = NODE_TRANSFORM(pOther)->m_kWorldPosition;
                    float fZ = kOtherPosition.z - kBound.m_kCenter.z;
                    float fY = kOtherPosition.y - kBound.m_kCenter.y;
                    float fX = kOtherPosition.x - kBound.m_kCenter.x;
                    float fDistanceSquared = fX * fX + fY * fY + fZ * fZ;
                    float fOtherDistance = sqrt(fDistanceSquared);
                    fOtherScore = fOtherDistance - fOtherScore - kBound.m_fRadius;
                }
                if (fOtherScore > fTestRadius) goto checkDuplicate;
            }
            pPrevious = pLink;
            pLink = pLink->m_pNext;
        }
        goto done;
    checkDuplicate:
        DynamicEffectLink* pMatch = pLink;
        while (pMatch) {
            if (pMatch->m_pEffect == pLight) break;
            pMatch = pMatch->m_pNext;
        }
        if (pMatch) return;
    }

done:
    if (pPrevious) {
        PrependAffectedNode(pLight, pNode);
        InsertLight(pPrevious, pLight);
    } else {
        PrependLight(pNode, pLight);
        PrependAffectedNode(pLight, pNode);
    }
    pNode->UpdateEffects();
}
