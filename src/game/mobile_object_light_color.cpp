// MobileObject: adding a colour to the light that light effects put on it.
#include <float.h>
#include <game/light_color.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <ni/NiNode.h>
#include <ni/NiPointLight.h>

// Makes the light for the object's light effects, if there is none yet.
void MobileObject::CreateSceneLight() {   // 0x005621f0
    if (!m_pLightMagicEffectData) {
        m_pLightMagicEffectData = new LightData;
        m_pLightMagicEffectData->m_spLight = new NiPointLight;
        m_pLightMagicEffectData->m_uiRadius = 0;
        m_pLightMagicEffectData->m_fDimmer = 1.0f;
        NiNode* pNode = m_pReference->m_spSceneNode;
        if (pNode) pNode->AttachChild(m_pLightMagicEffectData->m_spLight, false);
        m_afPositionAtLastLightUpdate[0] = FLT_MAX;
        m_afPositionAtLastLightUpdate[1] = FLT_MAX;
        m_afPositionAtLastLightUpdate[2] = FLT_MAX;
    }
}

// Adds to the colour of the light there is, or gives it this one.
void MobileObject::SetLightEffectColor(LightColor kColor) {   // 0x005623c0
    LightColor kLight = m_pLightMagicEffectData ? (LightColor&)m_pLightMagicEffectData->m_spLight->m_kDiffuse : LightColor(0.0f, 0.0f, 0.0f);
    SetLightEffectDiffuseCol(kLight.IsLit() ? (LightColor&)(kColor + kLight) : kColor);
}

LightColor MobileObject::GetLightEffectDiffuseCol() {   // 0x0051a8a0
    return m_pLightMagicEffectData ? *(LightColor*)&m_pLightMagicEffectData->m_spLight->m_kDiffuse : LightColor(0.0f, 0.0f, 0.0f);
}
