// WorldControllerRenderCamera::CameraData (MWSE's name): an NiCamera and its
// frustum settings. Code 0x004044d0-0x00404bda.
#include <mw/common.h>
#include <ni/NiCamera.h>
#include <game/screen_polygon.h>
#include <math.h>

#define DEG_TO_RAD 0.017453292f

// VC6 does not fold const floats: they are loaded from .rdata.
static const float s_fZero = 0.0f;

class CameraData {
public:
    CameraData();
    ~CameraData();
    void Reset();
    void ReleaseUnknown();
    void Shutdown();
    void UpdateFrustum();

    NiPointer<NiCamera> m_spCamera;       // +0x00
    NiPointer<NiRefObject> m_spUnknown;   // +0x04
    float m_fFov;                         // +0x08
    float m_fNear;                        // +0x0C
    float m_fFar;                         // +0x10
    int m_iWidth;                         // +0x14
    int m_iHeight;                        // +0x18
};
MW_ASSERT_SIZE(CameraData, 0x1C);

CameraData::CameraData() {
    Reset();
}

CameraData::~CameraData() {
    if (m_spCamera) {
        Reset();
    }
}

void CameraData::Reset() {
    m_fFov = s_fZero;
    m_fNear = s_fZero;
    m_fFar = s_fZero;
    m_iWidth = 0;
    m_iHeight = 0;
    m_spCamera = 0;
    m_spUnknown = 0;
}

void CameraData::Shutdown() {
    if (m_spCamera) {
        Reset();
    }
}

void CameraData::UpdateFrustum() {
    // Store the radians as a float before halving the angle.
    const float& fFovRadians = m_fFov * DEG_TO_RAD;
    NiFrustum kFrustum;
    kFrustum.m_fFar = m_fFar;
    kFrustum.m_fNear = m_fNear;
    double dTan = tan(fFovRadians * 0.5f);
    float fLeft = (float)-dTan;
    kFrustum.m_fLeft = fLeft;
    kFrustum.m_fRight = (float)dTan;
    kFrustum.m_fBottom = m_iHeight * (float)-dTan / m_iWidth;
    kFrustum.m_fTop = m_iHeight * (float)dTan / m_iWidth;
    ((DrawingCamera*)(NiCamera*)m_spCamera)->SetViewFrustum(kFrustum);
}

void CameraData::ReleaseUnknown() {
    m_spUnknown = 0;
    if (m_spCamera) {
        m_spCamera->m_spUnknown144 = 0;
    }
}
