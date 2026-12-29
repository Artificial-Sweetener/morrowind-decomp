// WorldControllerRenderTarget::Release.
#include <game/render_target.h>

void WorldControllerRenderTarget::Release() {   // 0x0042dda0
    if (m_pucPickPixels) operator delete(m_pucPickPixels);
    delete m_pSavedMaterials;
    delete m_pSavedAlphas;
    if (m_pUnknown64) operator delete(m_pUnknown64);
    Clear();
}
