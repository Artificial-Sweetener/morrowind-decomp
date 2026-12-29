// SetupCamera::Create: the camera of a WorldControllerRenderCamera. The body of
// DrawingCamera::SetViewFrustum (0x00404ce0) is also emitted here.
#include <game/camera_setup.h>
#include <game/ni_matrix.h>
#include <game/node_transform.h>
#include <game/screen_polygon.h>
#include <math.h>

#define DEG_TO_RAD 0.017453292f

// NiCamera, for making one: the class itself is only declared in part.
class NewCamera : public NiCamera {
public:
    NewCamera();                             // 0x006cc200
    char m_pad148[0x1E0 - 0x148];
};
MW_ASSERT_SIZE(NewCamera, 0x1E0);

static inline void SetViewPort(NiCamera* pCamera, const ViewPort& kPort) { ((DrawingCamera*)pCamera)->m_kViewPort = kPort; }

static inline void SetPerspective(SetupCamera* pData, float fFOVDegrees, float fNear, float fFar, int iWidth, int iHeight) {
    pData->m_fFOVDegrees = fFOVDegrees;
    pData->m_fNearPlaneDistance = fNear;
    pData->m_fFarPlaneDistance = fFar;
    pData->m_uiViewportWidth = iWidth;
    pData->m_uiViewportHeight = iHeight;
    float fTan = (float)tan(fFOVDegrees * DEG_TO_RAD * 0.5f);
    NiFrustum kFrustum;
    kFrustum.m_fFar = fFar;
    kFrustum.m_fNear = fNear;
    kFrustum.m_fLeft = -fTan;
    kFrustum.m_fRight = fTan;
    kFrustum.m_fBottom = iHeight * kFrustum.m_fLeft / iWidth;
    kFrustum.m_fTop = iHeight * fTan / iWidth;
    ((DrawingCamera*)(NiCamera*)pData->m_spCamera)->SetViewFrustum(kFrustum);
}

// NOT MATCHING YET (0x004046b0): 594 of 564 bytes. The logic is right. The
// original has used more of its inlining budget at the end, where it calls
// DecRefCount for spRenderer, and keeps the 1 of the exception state in ebx.
// Tried: helpers, setters and plain stores for the renderer, the position and
// the frustum, and if/else in place of the early return.
void SetupCamera::Create(NiPointer<NiCamera> spCamera, NiPointer<NiRenderer> spRenderer, int iWidth, int iHeight) {
    ViewPort kPort = { 0.0f, 1.0f, 1.0f, 0.0f };
    NiMatrix3 kRotation;                     // looks along the y axis, with z up
    kRotation.m_pEntry[0][0] = 0.0f;
    kRotation.m_pEntry[0][1] = 0.0f;
    kRotation.m_pEntry[0][2] = 1.0f;
    kRotation.m_pEntry[1][0] = 1.0f;
    kRotation.m_pEntry[1][1] = 0.0f;
    kRotation.m_pEntry[1][2] = 0.0f;
    kRotation.m_pEntry[2][0] = 0.0f;
    kRotation.m_pEntry[2][1] = 1.0f;
    kRotation.m_pEntry[2][2] = 0.0f;
    if (m_spCamera) Reset();
    if (spCamera) {
        m_spCamera = spCamera.m_pObject;
        return;
    }
    m_spCamera = new NewCamera;
    SetViewPort(m_spCamera, kPort);
    ((NodeTransform*)(NiCamera*)m_spCamera)->SetLocalRotation(kRotation);
    ((NodeTransform*)(NiCamera*)m_spCamera)->SetLocalPosition(NiPoint3::ZERO);
    m_spCamera->m_spUnknown144 = spRenderer;
    SetPerspective(this, 75.0f, 1.0f, 7168.0f, iWidth, iHeight);
}
