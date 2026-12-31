// WaterController: letting go of the water surface and the ripples.
#include <new>

#include <game/node_transform.h>
#include <game/water_controller.h>
#include <ni/NiAVObject.h>

// Grouping the ripple cleanup here preserves the destructor's inlining choices.
static inline void ReleaseRippleData(WaterController* pWater) {
    pWater->DeleteRipples();
    NiNode* pRippleNode = pWater->m_spRippleNode;
    if (pRippleNode) {
        pRippleNode->DecRefCount();
        pWater->m_spRippleNode.m_pObject = 0;
    }
}

WaterController::~WaterController() {
    delete m_pcSurfaceTexturePath;
    DeleteSurfaceTiles();
    delete m_pcRippleTexturePath;
    if (m_bUsePixelShader) {
        if (m_pShader) {
            delete m_pShader;
            m_pShader = 0;
        }
    } else {
        m_spFlipController = 0;
        ReleaseRippleData(this);
        m_spWaterAlpha = 0;
    }
    NiNode* pWaterNode = m_spWaterNode;
    if (pWaterNode) {
        NiNode* pParent = NODE_TRANSFORM(pWaterNode)->GetParent();
        if (pParent) pParent->DetachChild(pWaterNode);
        m_spWaterNode = 0;
    }
}

void WaterController::DeleteSurfaceTiles() {   // 0x0051e170
    if (!m_pSurfaceTiles) return;
    unsigned int uiCount = m_uiSurfaceTileCount * m_uiSurfaceTileCount;
    for (unsigned int i = 0; i < uiCount; i++) {
        NiAVObject* pTile = m_pSurfaceTiles[i];
        if (pTile) {
            NiNode* pParent = NODE_TRANSFORM(pTile)->GetParent();
            if (pParent) pParent->DetachChild(pTile);
            m_pSurfaceTiles[i] = 0;
        }
    }
    delete[] m_pSurfaceTiles;
    m_pSurfaceTiles = 0;
}
