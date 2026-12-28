// WaterController: letting go of the water surface and the ripples.
#include <new>

#include <game/node_transform.h>
#include <game/water_controller.h>
#include <ni/NiAVObject.h>

// NOT MATCHING YET (0x0051b880): the right size and the same steps; only which of
// the smart pointers' releases are inlined and which call DecRefCount differs (the
// original inlines the flip controller's, the water node's and, at the end, the
// alpha property's). Tried: helpers for each part, the parent taken in five ways,
// the water node let go of in a function of its own, extra inline steps.
WaterController::~WaterController() {
    delete m_pcSurfaceTexturePath;
    DeleteSurfaceTiles();
    delete m_pcRippleTexturePath;
    if (m_bUsePixelShader) {
        delete m_pShader;
        m_pShader = 0;
    } else {
        m_spFlipController = 0;
        DeleteRipples();
        m_spRippleNode = 0;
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
