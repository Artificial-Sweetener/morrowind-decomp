// Lights: the radius, the flicker, the animation, and letting a light go.
#include <string.h>
#include <math.h>
#include <game/item_data.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <game/affected_light.h>
#include <game/data_handler.h>
#include <game/light.h>
#include <game/light_flicker.h>
#include <game/mesh_data.h>
#include <game/asset_files.h>
#include <game/node_cast.h>
#include <game/reference.h>
#include <ni/NiLight.h>
#include <ni/NiNode.h>

// NiDynamicEffect's affected nodes: the first link is inside the light.
struct AffectedNodeList {
    bool IsEmpty() const { return !m_pNext && !m_pNode; }
    NiNode* GetHead() const { return m_pNode; }

    NiNode* m_pNode;
    AffectedNodeList* m_pNext;
};

struct AffectingLight : public NiLight {
    AffectedNodeList& GetAffectedNodes() { return *(AffectedNodeList*)m_aAffectedNodes; }
};

// The game keeps a light's radius in the red of its specular colour.
float GetLightRadius(NiLight* pLight) {   // 0x004d1b80
    return pLight ? pLight->m_kSpecular.r : 0.0f;
}

static inline AffectedNodeList& GetAffectedNodeHead(NiLight* pLight) {
    return ((AffectingLight*)pLight)->GetAffectedNodes();
}

static inline AffectedNodeList& DetachNodeAndGetHead(NiLight* pLight, AffectedNodeList& rCurrent) {
    NiNode* pNode = rCurrent.GetHead();
    ((AffectedLight*)pLight)->DetachAffectedNode(pNode);
    pNode->UpdateEffects();
    // Detaching can promote the next entry into the embedded head.
    return GetAffectedNodeHead(pLight);
}

void DetachAffectedNodes(NiLight* pLight) {   // 0x004d3360
    AffectedNodeList& rHead = GetAffectedNodeHead(pLight);
    AffectedNodeList* pCurrent = &rHead;
    while (!pCurrent->IsEmpty()) {
        pCurrent = &DetachNodeAndGetHead(pLight, *pCurrent);
    }
}

bool Light::LoadKeyframeFile() {   // 0x004d2590
    if (strlen(GetModelPath()) && HasKeyframeFile(GetModelPath())) {
        ReleaseModelAnimation();
        MeshData* pMeshData = g_pDataHandler->m_pNonDynamicData->m_pMeshData;
        m_pKeyframes = pMeshData->LoadKeyframes(GetModelPath(), "Special Anim");
        return m_pKeyframes != 0;
    }
    return false;
}

void Light::ReleaseModel(Reference* pReference) {   // 0x004d2600
    if (pReference->GetAttachedLightData()) {
        DetachAffectedNodes(pReference->GetAttachedLightData()->m_spLight);
    }
    if (m_iReferenceCount) m_iReferenceCount--;
    if (!m_iReferenceCount) {
        g_pDataHandler->m_pNonDynamicData->m_pMeshData->ReleaseMesh(AsNode(m_spSceneNode));
        m_spSceneNode = 0;
    }
}

bool Light::UpdateFlickerPulse(LightAttachmentData* pData, int iInternal) {   // 0x004d33a0
    return UpdateFlicker(*(const LightRef*)&pData->m_spLight, &pData->m_fFlickerPhase, iInternal);
}

enum LightAnimationFlag {
    LIGHT_FLICKER = 0x08,
    LIGHT_FLICKER_SLOW = 0x40,
    LIGHT_PULSE = 0x80,
    LIGHT_PULSE_SLOW = 0x100
};

static inline bool IsLightTimeZero(float fTime) {
    if (fTime > 0.0f) return fTime < 0.001f;
    return -fTime < 0.001f;
}

bool Light::UpdateFlicker(LightRef spLight, float* pfPhase, int iInternal) {   // 0x004d33d0
    const ItemData* pItemData = reinterpret_cast<const ItemData*>(iInternal);
    NiLight* pLight = spLight.m_pLight;
    bool bBurnedOut = false;
    if ((m_uiFlags & (LIGHT_FLICKER | LIGHT_FLICKER_SLOW | LIGHT_PULSE)) || (m_uiFlags & LIGHT_PULSE_SLOW) ||
        (pItemData && IsLightTimeZero(pItemData->m_fTimeLeft))) {
        float fStep = 0.1f;
        float fDimmer = pLight->m_fDimmer;
        if ((m_uiFlags & LIGHT_FLICKER_SLOW) || (m_uiFlags & LIGHT_PULSE_SLOW)) fStep = 0.05f;

        if (fDimmer < *pfPhase) {
            fDimmer += g_pWorldController->GetLightFlickerSimTicks() * fStep;
        } else {
            fDimmer -= g_pWorldController->GetLightFlickerSimTicks() * fStep;
        }
        pLight->m_fDimmer = fDimmer;
        ++pLight->m_uiRevisionID;

        if (fabs(fDimmer - *pfPhase) < fStep) {
            if (pItemData && IsLightTimeZero(pItemData->m_fTimeLeft)) {
                bBurnedOut = true;
            } else if (!(m_uiFlags & (LIGHT_FLICKER | LIGHT_FLICKER_SLOW))) {
                if ((m_uiFlags & LIGHT_PULSE) || (m_uiFlags & LIGHT_PULSE_SLOW)) {
                    if (*pfPhase > 0.5f) *pfPhase = 0.25f;
                    else *pfPhase = 1.0f;
                }
            } else {
                *pfPhase = (TES3_Rand(0) % 75) * 0.01f + 0.25f;
            }
        }
    }
    return bBurnedOut;
}
