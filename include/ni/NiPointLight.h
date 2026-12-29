// NiPointLight: a light radiating from a point, with attenuation.
#ifndef NI_POINT_LIGHT_H
#define NI_POINT_LIGHT_H

#include <ni/NiLight.h>

class NiPointLight : public NiLight {
public:
    NiPointLight() { SetAttenuation(0.0f, 1.0f, 0.0f); }
    static NiObject* CreateObject();
    static const NiRTTI m_RTTI;

    void SetAttenuation(float fConstant, float fLinear, float fQuadratic) {
        m_fConstantAttenuation = fConstant;
        m_fLinearAttenuation = fLinear;
        m_fQuadraticAttenuation = fQuadratic;
    }

    float m_fConstantAttenuation;  // +0xD0
    float m_fLinearAttenuation;    // +0xD4
    float m_fQuadraticAttenuation; // +0xD8
};
MW_ASSERT_OFFSET(NiPointLight, m_fLinearAttenuation, 0xD4);

#endif // NI_POINT_LIGHT_H
