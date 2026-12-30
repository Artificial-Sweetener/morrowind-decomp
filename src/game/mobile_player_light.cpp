// TES3::MobilePlayer: the light its magic effects give off.
#include <float.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <ni/NiNode.h>
#include <ni/NiPointLight.h>

// The same for the player; it goes into the first free place among the children.
void MobilePlayer::CreateSceneLight() {   // 0x0056b920
    if (!m_pLightMagicEffectData) {
        m_pLightMagicEffectData = new LightData;
        m_pLightMagicEffectData->m_spLight = new NiPointLight;
        m_pLightMagicEffectData->m_uiRadius = 0;
        m_pLightMagicEffectData->m_fDimmer = 1.0f;
        if (m_pLightMagicEffectData) {
            NiNode* pNode = m_pReference->m_spSceneNode;
            if (pNode) pNode->AttachChild(m_pLightMagicEffectData->m_spLight, true);
        }
        m_afPositionAtLastLightUpdate[0] = FLT_MAX;
        m_afPositionAtLastLightUpdate[1] = FLT_MAX;
        m_afPositionAtLastLightUpdate[2] = FLT_MAX;
    }
}

void MobilePlayer::RemoveSceneLight() {
    if (m_pLightMagicEffectData && m_pReference) {
        DetachAffectedNodes(m_pLightMagicEffectData->m_spLight);
        if (Is3rdPerson()) {
            NiNode* pNode = m_pReference->m_spSceneNode;
            if (pNode) pNode->DetachChild(m_pLightMagicEffectData->m_spLight);
        } else {
            NiNode* pNode = m_pFirstPersonReference->m_spSceneNode;
            if (pNode) pNode->DetachChild(m_pLightMagicEffectData->m_spLight);
        }
        m_pLightMagicEffectData->m_spLight = 0;
        delete m_pLightMagicEffectData;
        m_pLightMagicEffectData = 0;
    }
}

void MobilePlayer::ReattachSceneLight(bool bKeepAttached) {
    if (m_pLightMagicEffectData) {
        if (!bKeepAttached) {
            NiNode* pNode = m_pReference->m_spSceneNode;
            if (pNode) pNode->DetachChild(m_pLightMagicEffectData->m_spLight);
        }
        NiNode* pNode = m_pReference->m_spSceneNode;
        if (pNode) pNode->AttachChild(m_pLightMagicEffectData->m_spLight, true);
    }
}
