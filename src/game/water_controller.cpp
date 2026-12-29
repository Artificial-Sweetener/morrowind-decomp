// WaterController: its defaults, the ripples in use, and the water's place.
#include <float.h>
#include <math.h>
#include <string.h>

#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/node_cast.h>
#include <game/node_transform.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

// The settings Morrowind.ini may change in Load.
WaterController::WaterController() {   // 0x0051b700
    m_pcSurfaceTexturePath = 0;
    m_uiSurfaceTileCount = 8;
    m_pSurfaceTiles = 0;
    m_bWaterShown = true;
    m_pcRippleTexturePath = 0;
    m_spFlipController = 0;
    m_spTexturing = 0;
    m_fSurfaceBeginTime = FLT_MAX;
    m_fSurfaceEndTime = FLT_MAX;
    m_fTime = 0.0f;
    m_pRipples = 0;
    m_uiSurfaceFrameCount = 32;
    m_uiRippleFrameCount = 1;
    m_fRippleSize = 16.0f;
    m_fRippleLifetime = 5.0f;
    m_afRippleScale[0] = 0.25f;
    m_afRippleScale[1] = 8.0f;
    m_afRippleAlphas[0] = 0.7f;
    m_afRippleAlphas[1] = 0.1f;
    m_afRippleAlphas[2] = 0.01f;
    m_fRippleRotSpeed = 0.5f;
    m_uiMaxNumberRipples = 100;
    m_iNearWaterRadius = 150;
    m_iNearWaterPoints = 20;
    m_fUnderwaterFrequency = 0.5f;
    m_fUnderwaterVolume = 0.75f;
    m_fNearWaterIndoorTolerance = 256.0f;
    m_fNearWaterOutdoorTolerance = 512.0f;
    strcpy(m_acNearWaterIndoorID, "NearWaterIndoorLoop");
    strcpy(m_acNearWaterOutdoorID, "NearWaterOutdoorLoop");
    m_pShader = 0;
    m_uiSurfaceFPS = 15;
}

// The centre of a cell of the grid.
static inline float GetCellCenter(int iGrid) { return (float)(iGrid * 8192) + 4096.0f; }

void WaterController::SetCentralGrid(int iX, int iY) {   // 0x0051ba20
    NiPoint3 kPosition(GetCellCenter(iX), GetCellCenter(iY), -1.0f);
    Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
    if (pInterior) {
        if (!(pInterior->GetCellFlags() & 2)) {
            m_bWaterShown = false;
            m_spWaterNode->SetAppCulled(true);
            return;
        }
        kPosition.z = pInterior->GetWaterLevel();
    }
    m_bWaterShown = true;
    m_spWaterNode->SetAppCulled(false);
    if (m_bUsePixelShader) MarkReflectionOutdated();
    NODE_TRANSFORM(m_spWaterNode)->SetLocalPosition(kPosition);
    m_spWaterNode->Update(0.0f, false, true);
}

// The same as GetCurrentWaterLevel.
static inline float GetWaterLevel() {
    Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
    float fLevel = 0.0f;
    if (pInterior) {
        if (pInterior->m_uiCellFlags & 2) return pInterior->GetWaterLevel();
        fLevel = -FLT_MAX;
    }
    return fLevel;
}

static inline void AddShaderRipple(WaterShader* pShader, float fX, float fY) {
    if (pShader) pShader->AddRipple(fX, fY);
    else LogMessage("water is null!\n");
}

// Nothing happens where there is a ripple less than half done. With no hidden one
// to take, an active ripple replaces the oldest active one; any other ripple
// takes the first active one it finds, or else the oldest of its own kind.
void WaterController::CreateRipple(float fX, float fY, float fScale, float fSpeed, bool bActive) {   // 0x0051c1e0
    if (m_bUsePixelShader) {
        NiPoint3 kPosition(fX, fY, GetWaterLevel());
        const NiPoint3& kOrigin = NODE_TRANSFORM(m_spWaterNode)->m_kWorldPosition;
        kPosition.x -= kOrigin.x;
        kPosition.y -= kOrigin.y;
        kPosition.z -= kOrigin.z;
        AddShaderRipple(m_pShader, kPosition.x, kPosition.y);
        return;
    }
    unsigned int i;
    for (i = 0; i < m_uiMaxNumberRipples; i++) {
        Ripple* pRipple = &m_pRipples[i];
        if (!pRipple->m_spShape->GetAppCulled()) {
            float fTime = pRipple->m_spAlphaController->m_fLastTime;
            if (fTime <= m_fRippleLifetime * 0.5f) {
                const NiPoint3& kPosition = NODE_TRANSFORM((NiAVObject*)pRipple->m_spShape)->m_kWorldPosition;
                if (fabs(fX - kPosition.x) < 10.0 && fabs(fY - kPosition.y) < 10.0) return;
            }
        }
    }
    Ripple* pFree = 0;
    Ripple* pOldest = 0;
    float fOldestTime = 0.0f;
    for (i = 0; i < m_uiMaxNumberRipples; i++) {
        Ripple* pRipple = &m_pRipples[i];
        if (pRipple->m_spShape->GetAppCulled()) {
            if (!pFree) pFree = pRipple;
        } else if (!bActive || pRipple->m_bActive) {
            if (!bActive && pRipple->m_bActive) {
                if (!pFree) pFree = pRipple;
            } else {
                float fTime = pRipple->m_spAlphaController->m_fLastTime * pRipple->m_spAlphaController->m_fFrequency;
                if (fTime > fOldestTime) {
                    fOldestTime = fTime;
                    pOldest = pRipple;
                }
            }
        }
    }
    if (!pFree) pFree = pOldest;
    if (pFree) {
        NiPoint3 kPosition(fX, fY, GetWaterLevel() - 1.0f);
        const NiPoint3& kOrigin = NODE_TRANSFORM(m_spRippleNode)->m_kWorldPosition;
        kPosition.x -= kOrigin.x;
        kPosition.y -= kOrigin.y;
        kPosition.z -= kOrigin.z;
        NODE_TRANSFORM((NiAVObject*)pFree->m_spShape)->SetLocalPosition(kPosition);
        pFree->m_bActive = bActive;
        SetRippleSpeed(pFree, fScale, fSpeed);
        if (!NODE_TRANSFORM((NiAVObject*)pFree->m_spShape)->GetParent() && m_spRippleNode) {
            m_spRippleNode->AttachChild(pFree->m_spShape, true);
            pFree->m_spShape->UpdateProperties();
            pFree->m_spShape->UpdateEffects();
        }
        pFree->m_spShape->SetAppCulled(false);
        pFree->m_spShape->Update(0.0f, true, true);
    }
}

void WaterController::Update() {   // 0x0051c880
    if (!m_bWaterShown || g_pWorldController->m_bFlagMenuMode) return;
    if (m_bUsePixelShader) {
        m_pShader->Update();
        return;
    }
    if (m_fSurfaceBeginTime == FLT_MAX) {
        m_fSurfaceBeginTime = 0.0f;
        m_fSurfaceEndTime = 4.27f;
        m_fTime = 0.0f;
        m_spFlipController->SetSecondsPerFrame(1.0f / m_uiSurfaceFPS);
        m_spFlipController->Start(-NI_INFINITY);
    }
    float fDeltaTime = g_pWorldController->m_fDeltaTime;
    m_fTime += fDeltaTime;
    Ripple* pRipple = m_pRipples;
    for (unsigned int i = 0; i < m_uiMaxNumberRipples; pRipple++, i++) {
        if (!pRipple->m_spShape->GetAppCulled()) {
            NodeController* pController = pRipple->m_spAlphaController;
            float fTime = pController->m_fLastTime;
            float fFrequency = pController->m_fFrequency;
            float fEndTime = pController->m_fEndKeyTime;
            if (fTime * fFrequency >= fEndTime) pRipple->m_spShape->SetAppCulled(true);
            else pRipple->m_spShape->Update(fTime + fDeltaTime, true, true);
        }
    }
    if (m_spFlipController) m_spFlipController->Update(m_fTime);
}

void WaterController::SetRainAmount(float fAmount) {   // 0x0051dab0
    if (m_bUsePixelShader == true && m_pShader) {
        if (fAmount > 0.1f && fAmount <= 1.0f) {
            m_pShader->m_bRaining = true;
            m_pShader->m_fRainRipplesPerSecond = fAmount * 100.0f;
        } else {
            m_pShader->m_bRaining = false;
            m_pShader->m_fRainRipplesPerSecond = 0.0f;
        }
    }
}

static inline KeyframeController* AsKeyframeController(NodeController* pController) {
    if (pController) return (KeyframeController*)(IsKindOf(pController, &NiKeyframeController::m_RTTI) ? pController : 0);
    return 0;
}

// Neither may be zero.
void WaterController::SetRippleSpeed(Ripple* pRipple, float fScale, float fSpeed) {   // 0x0051e860
    if (pRipple && pRipple->m_spShape) {
        NiAVObject* pShape = pRipple->m_spShape;
        if (fScale == 0.0f) fScale = 0.01f;
        if (fSpeed == 0.0f) fSpeed = 0.001f;
        pRipple->m_spAlphaController->m_fFrequency = fSpeed;
        for (NodeController* pController = ((ControlledObject*)pShape)->GetControllers(); pController; pController = pController->m_pNext) {
            pController->m_fFrequency = fSpeed;
            KeyframeController* pKeyframes = AsKeyframeController(pController);
            if (pKeyframes && pKeyframes->m_spKeys) {
                unsigned int uiKeys = pKeyframes->m_spKeys->m_uiScaleKeys;
                FloatKey* pKeys = pKeyframes->m_spKeys->m_pScaleKeys;
                if (pKeys) {
                    while (uiKeys--) pKeys[uiKeys].m_fValue = m_afRippleScale[uiKeys] * fScale;
                }
            }
        }
    }
}

void WaterController::HideRipples() {   // 0x0051c440
    if (m_pRipples) {
        for (unsigned int i = 0; i < m_uiMaxNumberRipples; i++) m_pRipples[i].m_spShape->SetAppCulled(true);
    }
}
