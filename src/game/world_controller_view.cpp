// WorldController::SetViewWidth, and the same for one camera.
#include <windows.h>
#include <math.h>
#include <game/mouse_controller.h>
#include <game/node_transform.h>
#include <game/render_target.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// Half of the horizontal field of view, 37.5 degrees.
#define HALF_VIEW_ANGLE 0.6544984579086304

static inline WorldControllerRenderTarget* AsRenderTarget(char* pcField) {
    return (WorldControllerRenderTarget*)pcField;
}

void WorldController::SetViewWidth(int iViewWidth) {   // 0x0040f2a0
    float fWidth = iViewWidth;
    float fRadius = fWidth * 0.5f / (float)sin(HALF_VIEW_ANGLE);
    if (GetPrivateProfileInt("General", "Clip One To One Float", 1, ".\\Morrowind.ini")) {
        m_fProjectionDistance = ceil(cos(HALF_VIEW_ANGLE) * fRadius);
    } else {
        m_fProjectionDistance = (float)cos(HALF_VIEW_ANGLE) * fRadius;
    }
    m_pMouseController->SetDepth(m_fProjectionDistance);
    RenderView kView;
    kView.m_iHeight = m_iViewHeight;
    kView.m_iWidth = iViewWidth;
    kView.m_pRenderer = m_pRenderer;
    if (m_kWorldCamera.m_pRenderer) m_kWorldCamera.SetView(&kView);
    if (m_kArmCamera.m_pRenderer) m_kArmCamera.SetView(&kView);
    if (m_kMenuCamera.m_pRenderer) m_kMenuCamera.SetView(&kView);
    if (m_kSplashscreenCamera.m_pRenderer) m_kSplashscreenCamera.SetView(&kView);
    if (AsRenderTarget(m_aCharacterRenderTarget)->m_pRenderer) AsRenderTarget(m_aCharacterRenderTarget)->SetView(&kView, 512);
    if (AsRenderTarget(m_aMapRenderTargetHead)->m_pRenderer) AsRenderTarget(m_aMapRenderTargetHead)->SetView(&kView, 256);
    if (m_kShadowCamera.m_pRenderer) m_kShadowCamera.SetView(&kView);
    if (m_pMenuController) {
        m_pMenuController->UpdateViewSize();
        NODE_TRANSFORM(m_pMenuController->GetMainNode())->m_kLocalPosition = NiPoint3(0.0f, m_fProjectionDistance, 0.0f);
        NODE_TRANSFORM(m_pMenuController->GetHelpNode())->m_kLocalPosition = NiPoint3(0.0f, m_fProjectionDistance, 0.0f);
    }
    if (m_pNodeCursor) CreateFilters();
    if (m_kMenuCamera.m_spRoot) m_kMenuCamera.m_spRoot->Update(0.0f, false, true);
}
