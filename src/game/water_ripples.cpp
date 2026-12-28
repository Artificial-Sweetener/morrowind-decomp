// WaterController: making the ripples, which all wait hidden until something
// disturbs the water.
#include <new>
#include <stdio.h>
#include <string.h>

#include <game/debug.h>
#include <game/node_controllers.h>
#include <game/node_properties.h>
#include <game/quaternion.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/water_controller.h>

int ResolveAssetPath(const char* pcPath, char* pcFound);   // 0x0047a960
extern const NiPoint3 g_kPaletteWhite;                     // 0x007de818

// A ripple grows and fades, and turns a little, over its lifetime.
void WaterController::CreateRipples(NiNode* pParent) {   // 0x0051c9a0
    if (m_bUsePixelShader) return;
    char* pcName = g_kThreadSafeStringBuffer.Get();
    TriShapeData* pSquare = 0;
    DeleteRipples();
    m_pRipples = new Ripple[m_uiMaxNumberRipples];
    memset(m_pRipples, 0, m_uiMaxNumberRipples * sizeof(Ripple));
    Texture** apTextures = new Texture*[m_uiRippleFrameCount];
    apTextures[0] = 0;
    unsigned int uiFound = 0;
    unsigned int uiFrame;
    for (uiFrame = 0; uiFrame < m_uiRippleFrameCount; uiFrame++) {
        sprintf(pcName, "%s%02d.TGA", m_pcRippleTexturePath, uiFrame);
        if (ResolveAssetPath(pcName, pcName)) {
            apTextures[uiFound] = CreateSourceTexture(pcName, &g_kDefaultTexturePreferences);
            if (apTextures[uiFound]) uiFound++;
        }
    }
    bool bMissing = m_uiRippleFrameCount > uiFound;
    m_uiRippleFrameCount = uiFound;
    if (uiFound) pSquare = CreateSquare(m_fRippleSize, apTextures[0]->GetWidth(), 1, true, false);
    if (!pSquare) m_uiMaxNumberRipples = 0;
    if (m_uiMaxNumberRipples) {
        FloatData* pAlphas = new FloatData;
        FloatKey* pAlphaKeys = new FloatKey[3];
        pAlphaKeys[0].SetValue(m_afRippleAlphas[0]);
        pAlphaKeys[0].SetTime(0.0f);
        pAlphaKeys[1].SetValue(m_afRippleAlphas[1]);
        pAlphaKeys[1].SetTime(m_fRippleLifetime * 0.75f);
        pAlphaKeys[2].SetValue(m_afRippleAlphas[2]);
        pAlphaKeys[2].SetTime(m_fRippleLifetime);
        pAlphas->SetKeys(pAlphaKeys, 3, AnimationKey::KEY_LINEAR);
        VertexColorProperty* pVertexColor = new VertexColorProperty;
        pVertexColor->SetSourceMode(VertexColorProperty::SOURCE_IGNORE);
        pVertexColor->SetLightingMode(VertexColorProperty::LIGHTING_EMISSIVE);
        for (unsigned int i = 0; i < m_uiMaxNumberRipples; i++) {
            Ripple* pRipple = &m_pRipples[i];
            pRipple->m_spShape = new TriShape(pSquare);
            NODE_PROPERTIES(pRipple->m_spShape)->AttachProperty(pVertexColor);
            sprintf(pcName, "Water Ripple %d", i);
            NODE_PROPERTIES(pRipple->m_spShape)->SetName(pcName);

            MaterialProperty* pMaterial = new MaterialProperty;
            pMaterial->SetAmbient(g_kPaletteWhite);
            pMaterial->SetDiffuse(g_kPaletteWhite);
            pMaterial->SetSpecular(g_kPaletteWhite);
            pMaterial->SetEmittance(g_kPaletteWhite);
            pMaterial->SetShine(1.0f);
            pMaterial->SetAlpha(1.0f);
            NODE_PROPERTIES(pRipple->m_spShape)->AttachProperty(pMaterial);

            AlphaController* pFade = new AlphaController(pAlphas);
            pFade->SetTimingType(NodeController::TIMING_APP_INIT);
            pFade->SetCycleType(NodeController::CYCLE_CLAMP);
            pFade->SetBeginKeyTime(0.0f);
            pFade->SetEndKeyTime(m_fRippleLifetime);
            pFade->SetPhase(0.0f);
            pFade->SetFrequency(1.0f);
            pFade->SetTarget(pMaterial);
            pFade->SetActive(true);
            pFade->Start(-NI_INFINITY);
            pRipple->m_spAlphaController = pFade;

            TexturingProperty* pTexturing = new TexturingProperty;
            pTexturing->SetBaseTexture(apTextures[0]);
            pTexturing->SetBaseFilterMode(TextureMap::FILTER_BILINEAR_MIP_NEAREST);
            pTexturing->m_eApplyMode = TexturingProperty::APPLY_MODULATE;
            NODE_PROPERTIES(pRipple->m_spShape)->AttachProperty(pTexturing);

            FlipController* pFlip = new FlipController;
            pFlip->SetTimingType(NodeController::TIMING_APP_INIT);
            pFlip->SetCycleType(NodeController::CYCLE_LOOP);
            pFlip->SetFirstTime(0.0f);
            pFlip->SetSecondsPerFrame(1.0f / m_uiSurfaceFPS);
            for (uiFrame = 0; uiFrame < m_uiRippleFrameCount; uiFrame++) {
                if (apTextures[uiFrame]) pFlip->SetTexture(apTextures[uiFrame], uiFrame);
            }
            pFlip->Start(-NI_INFINITY);
            pFlip->SetTarget(pTexturing);

            KeyframeData* pMovement = new KeyframeData;
            FloatKey* pScaleKeys = new FloatKey[2];
            pScaleKeys[0].SetValue(m_afRippleScale[0]);
            pScaleKeys[0].SetTime(0.0f);
            pScaleKeys[1].SetValue(m_afRippleScale[1]);
            pScaleKeys[1].SetTime(m_fRippleLifetime);
            pMovement->SetScaleKeys(pScaleKeys, 2, AnimationKey::KEY_LINEAR);
            RotationKey* pRotationKeys = new RotationKey[2];
            pRotationKeys[0].SetValue(Quaternion::IDENTITY);
            pRotationKeys[0].SetTime(0.0f);
            Quaternion kRotation;
            pRotationKeys[1].SetValue(*kRotation.FromAngleAxis(m_fRippleRotSpeed * 6.283f, g_kVfxUpAxis));
            pRotationKeys[1].SetTime(m_fRippleLifetime);
            pMovement->SetRotationKeys(pRotationKeys, 2, AnimationKey::KEY_LINEAR);

            KeyframeController* pMover = new KeyframeController(pMovement);
            pMover->SetTimingType(NodeController::TIMING_APP_INIT);
            pMover->SetCycleType(NodeController::CYCLE_CLAMP);
            pMover->SetBeginKeyTime(0.0f);
            pMover->SetEndKeyTime(m_fRippleLifetime);
            pMover->SetPhase((i % 20) * 0.05f);
            pMover->SetFrequency(1.0f);
            pMover->SetTarget(pRipple->m_spShape);
            pMover->SetActive(true);
            pMover->Start(-NI_INFINITY);

            pParent->AttachChild(pRipple->m_spShape, true);
            pRipple->m_spShape->SetAppCulled(true);
        }
    }
    if (bMissing) ReportWarning("Water Ripple art assets do not match .ini settings.\r\n");
    delete[] apTextures;
}
