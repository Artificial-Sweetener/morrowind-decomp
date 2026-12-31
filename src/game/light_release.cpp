// Lights: the radius, the flicker, the animation, and letting a light go.
#include <string.h>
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

// NOT MATCHING YET (0x004d3360): 52 bytes against 50. The original keeps the
// list's address in edi and the light in ebx, and copies edi to eax on each
// pass; ours addresses the list from the light. Pointers, references, list
// members and inline tests of the list all give the same code.
void DetachAffectedNodes(NiLight* pLight) {
    AffectedNodeList& rNodes = ((AffectingLight*)pLight)->GetAffectedNodes();
    while (!rNodes.IsEmpty()) {
        NiNode* pNode = rNodes.GetHead();
        ((AffectedLight*)pLight)->DetachAffectedNode(pNode);
        pNode->UpdateEffects();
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

// NOT MATCHING YET (0x004d2600): 196 bytes against 194, from the inlined
// DetachAffectedNodes above.
void Light::ReleaseModel(Reference* pReference) {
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
