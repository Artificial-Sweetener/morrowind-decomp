// WorldControllerRenderCamera::SetView.
#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiNode.h>
#include <ni/NiRenderer.h>

struct ViewedCamera : public WorldControllerRenderCamera::CameraData {
    void SetView(NiPointer<NiRenderer> spRenderer, int iWidth, int iHeight);   // 0x00404a30: working name
};

void WorldControllerRenderCamera::SetView(const RenderView* pView) {   // 0x00433810
    m_pRenderer = pView->m_pRenderer;
    if (m_spCameraRoot) ((ViewedCamera*)&m_kCameraData)->SetView(m_pRenderer, pView->m_iWidth, pView->m_iHeight);
}
