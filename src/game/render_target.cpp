// WorldControllerRenderTarget: getting at the pixels of what was drawn.
#include <math.h>
#include <string.h>
#include <game/debug.h>
#include <game/node_cast.h>
#include <game/render_target.h>
#include <ni/NiClasses.h>
#include <ni/NiRenderer.h>

// The copy is made opaque; nothing drawn to the target sets its alpha.
void WorldControllerRenderTarget::UpdateReadback(bool bSkip) {   // 0x0042f6f0
    if (!bSkip) {
        D3DLockedRect* pLocked = LockRenderTarget(0);
        if (pLocked) {
            unsigned char* pucBits = pLocked->pBits;
            for (int y = 0; y < m_iHeight; y++) {
                for (unsigned int x = 0; x < m_iWidth; x++) (pucBits + pLocked->Pitch * y)[x * 4 + 3] = 0xFF;
            }
            CopyToReadback(pLocked);
            UnlockRenderTarget(pLocked, false);
        }
    }
}

// Makes a new texture of the pixels, with red and blue the other way round.
void WorldControllerRenderTarget::CopyToReadback(D3DLockedRect* pLocked) {   // 0x0042f830
    m_spReadbackTexture = 0;
    if (GetRenderedTexture().m_pObject != 0 && pLocked) {
        PixelData* pPixelData = new PixelData(m_iWidth, m_iHeight, PixelFormat(1), 1);
        unsigned char* pucPixels = pPixelData->m_pucPixels + pPixelData->m_puiOffsets[0];
        memcpy(pucPixels, pLocked->pBits, m_iWidth * m_iHeight * 4);
        for (unsigned int i = 0; i < (unsigned int)(m_iWidth * m_iHeight * 4); i += 4) {
            unsigned char ucFirst = pucPixels[i];
            pucPixels[i] = pucPixels[i + 2];
            pucPixels[i + 2] = ucFirst;
        }
        TextureFormatPreferences kPreferences;
        kPreferences.m_iPixelLayout = 2;
        kPreferences.m_iAlpha = 2;
        kPreferences.m_iMipmaps = 0;
        pPixelData->MarkChanged();
        m_spReadbackTexture = CreateSourceTexture(pPixelData, &kPreferences);
    }
}

NiPointer<RenderedTexture> WorldControllerRenderTarget::CreateFogTexture() {   // 0x0042f9d0
    if (m_pRenderer) {
        TextureFormatPreferences kPreferences;
        kPreferences.m_iPixelLayout = 5;
        kPreferences.m_iMipmaps = 0;
        kPreferences.m_iAlpha = 0;
        NiPointer<RenderedTexture> spTexture = CreateRenderedTexture(64, 64, m_pRenderer, &kPreferences);
        return spTexture.m_pObject;
    }
    return (RenderedTexture*)0;
}

// The green of a fog texture's pixel; the position is from 0 to 1. 0 outside.
// Original bug: 64 counts as inside.
unsigned char WorldControllerRenderTarget::GetFogOfWarPixel(NiPointer<RenderedTexture> spTexture, float fX, float fY) {   // 0x0042fe20
    unsigned short usX = (unsigned short)floor(fX * 64.0f);
    unsigned short usY = (unsigned short)floor(fY * 64.0f);
    if (usX > 64 || usY > 64) return 0;
    D3DLockedRect* pLocked = LockRenderTarget(spTexture.m_pObject);
    if (!pLocked) {
        DebugTrace("get fow pixel : locked surface returned NULL");
        return 0;
    }
    int iOffset = pLocked->Pitch * usY + usX * 4 + 1;
    unsigned char ucGreen = pLocked->pBits[iOffset];
    UnlockRenderTarget(pLocked, false);
    return ucGreen;
}

// VC6 inlines this reset and leaves the nested reference release as a call.
static inline void ClearPickVertexColor(NiPointer<VertexColorProperty>& spColor) {
    VertexColorProperty* pColor = spColor.m_pObject;
    if (pColor) {
        pColor->DecRefCount();
        spColor.m_pObject = 0;
    }
}

// Release and the destructor free the owned buffers and surfaces before the reset.
void WorldControllerRenderTarget::Clear() {   // 0x0042d410
    m_uiRendererWidth = 0;
    m_uiRendererHeight = 0;
    m_iUnknown48 = 0;
    m_spRenderedTexture = 0;
    m_spZBuffer = 0;
    m_spSorter = 0;
    m_spLight = 0;
    m_pOtherScene = 0;
    m_pMemorySurface = 0;
    m_pTextureSurface = 0;
    m_pUnknown64 = 0;
    m_spReadbackTexture = 0;
    m_bPickingReady = false;
    m_pucPickPixels = 0;
    m_spPickAlpha = 0;
    ClearPickVertexColor(m_spPickVertexColor);
    m_pSavedMaterials = 0;
    m_pSavedAlphas = 0;
}
