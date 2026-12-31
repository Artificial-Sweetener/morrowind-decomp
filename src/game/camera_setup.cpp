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

template <class T>
static inline void AssignPointer(NiPointer<T>& spTarget, T* pObject) {
    if (spTarget.m_pObject != pObject) {
        if (spTarget.m_pObject) spTarget.m_pObject->DecRefCount();
        spTarget.m_pObject = pObject;
        if (pObject) ++pObject->m_uiRefCount;
    }
}

static inline void SetViewPort(NiCamera* pCamera, const ViewPort& kPort) { ((DrawingCamera*)pCamera)->m_kViewPort = kPort; }

static inline void SetRenderer(NiCamera* pCamera, const NiPointer<NiRenderer>& spRenderer) {
    AssignPointer(pCamera->m_spUnknown144, (NiRefObject*)spRenderer);
}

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
    // VC6 spills the shared negation before copying it to the frustum.
    float fLeft = -fTan;
    kFrustum.m_fLeft = -fTan;
    kFrustum.m_fRight = fTan;
    kFrustum.m_fBottom = iHeight * fLeft / iWidth;
    kFrustum.m_fTop = iHeight * fTan / iWidth;
    ((DrawingCamera*)(NiCamera*)pData->m_spCamera)->SetViewFrustum(kFrustum);
}

static inline void SetCameraTransform(SetupCamera* pData, const ViewPort& kPort, const NiMatrix3& kRotation) {
    SetViewPort(pData->m_spCamera, kPort);
    ((NodeTransform*)(NiCamera*)pData->m_spCamera)->SetLocalRotation(kRotation);
    ((NodeTransform*)(NiCamera*)pData->m_spCamera)->SetLocalPosition(NiPoint3::ZERO);
}

// Keep the nested reference releases out of line in this function.
#pragma inline_depth(1)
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
    if (m_spCamera.m_pObject) Reset();
    if (spCamera) {
        AssignPointer(m_spCamera, spCamera.m_pObject);
        return;
    }
    AssignPointer(m_spCamera, (NiCamera*)new NewCamera);
    SetCameraTransform(this, kPort, kRotation);
    SetRenderer(m_spCamera, spRenderer);
    SetPerspective(this, 75.0f, 1.0f, 7168.0f, iWidth, iHeight);
}
