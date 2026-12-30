// Player camera placement at the head node or on an orbit around the actor.
#include <math.h>
#include <game/actor_animation_controller.h>
#include <game/global_setters.h>
#include <game/input_controller.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/npc.h>
#include <game/point_argument.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/shadow_manager.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>

static const int GMST_i1stPersonSneakDelta = 0x43D;

extern float g_fOrbitAngle;            // 0x007d00c8
extern float g_fPlayerEyeHeight;       // 0x007d1558
extern const NiPoint3 g_kVfxUpAxis;    // 0x007de6c0

void TransformPoints(const NiMatrix3& kRotation, const NiPoint3& kTranslation, unsigned int uiCount,
                     const NiPoint3* pPoints, NiPoint3* pResults);   // 0x006e8760

struct CameraOrbit {
    float ClipOffset(PointArgument kOrigin, NiPoint3* pOffset);   // 0x005434f0
};

struct TrackingCamera {
    bool LookAt(const NiPoint3& kTarget, const NiPoint3& kUp);   // 0x006cd5d0
};

static inline bool IsPOVHeld() { return g_uc7D00C4 != 0; }

static inline float PlayerRaceHeight() {
    return ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC->GetRace()->GetHeight(
        ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC->IsFemale());
}

static inline void TransformCameraOffset(bool& bOrbit, NiPoint3& kOffset, const NiMatrix3& kBodyRotation,
                                         const NiMatrix3& kViewRotation, const float* pfOffset) {
    NiMatrix3 kRotation;
    kBodyRotation.Multiply(&kRotation, kViewRotation);
    kOffset = NiPoint3::ZERO;
    bOrbit = false;
    TransformPoints(kRotation, NiPoint3::ZERO, 1, (const NiPoint3*)pfOffset, &kOffset);
}

static inline void ApplyOffset(NiPoint3& kPosition, const NiPoint3& kOffset) {
    NiPoint3 kDelta;
    kDelta = kOffset;
    kPosition.x += kDelta.x;
    kPosition.y += kDelta.y;
    kPosition.z += kDelta.z;
}

void PlayerAnimationController::UpdateCameraPosition() {   // 0x00542e60
    NiPoint3 kPosition;
    if (m_bIs3rdPerson || !m_pFirstPersonHeadCameraNode) {
        NiPoint3 kOffset = NiPoint3();
        bool bOrbit;
        TransformCameraOffset(bOrbit, kOffset, m_kRotation, m_kUnknown70, m_afCameraOffset);
        kPosition = *m_pMobileActor->GetReferencePosition();
        kPosition.z += g_fPlayerEyeHeight;

        if (m_bIs3rdPerson && IsPOVHeld()) bOrbit = true;
        if (!m_iVanityCameraEnabled && !bOrbit) {
            ((CameraOrbit*)this)->ClipOffset(kPosition, &kOffset);
        } else {
            kOffset = NiPoint3::ZERO;
            float fHeight = PlayerRaceHeight() * 100.0f;
            float& fElevation = *(float*)&m_iUnknownF4;
            fElevation += g_pWorldController->m_pInputController->GetMouseMovement(2) * 0.25f;
            float fMin = fHeight * -0.5f;
            fElevation = fElevation < fMin ? fMin : fElevation;
            fElevation = fElevation > fHeight ? fHeight : fElevation;
            m_iUnknownF8 += g_pWorldController->m_pInputController->GetMouseMovement(3) / -15;
            m_iUnknownF8 = m_iUnknownF8 < 75 ? 75 : m_iUnknownF8;
            m_iUnknownF8 = m_iUnknownF8 > 500 ? 500 : m_iUnknownF8;
            if (m_iVanityCameraEnabled) g_fOrbitAngle += g_pWorldController->m_fDeltaTime * 0.05f;
            else g_fOrbitAngle += g_pWorldController->m_pInputController->GetMouseMovement(1) * (1.0f / 120.0f);
            if (g_fOrbitAngle < 0.0f) {
                while (g_fOrbitAngle < 0.0f) g_fOrbitAngle += 6.2831853f;
            } else {
                while (g_fOrbitAngle > 6.2831853f) g_fOrbitAngle -= 6.2831853f;
            }
            kOffset.z = fElevation;
            kOffset.x = (float)(sin(g_fOrbitAngle) * m_iUnknownF8);
            kOffset.y = (float)(cos(g_fOrbitAngle) * m_iUnknownF8);
            if (m_iUnknownFC) {
                // The arm camera stays at the eye while the other two orbit.
                CopyPoint(&NODE_TRANSFORM(g_pWorldController->m_kArmCamera.m_spCameraRoot)->m_kLocalPosition, &kPosition);
                ((CameraOrbit*)this)->ClipOffset(kPosition, &kOffset);
                ApplyOffset(kPosition, kOffset);
                CopyPoint(&NODE_TRANSFORM(g_pWorldController->m_kWorldCamera.m_spCameraRoot)->m_kLocalPosition, &kPosition);
                NODE_TRANSFORM(g_pWorldController->m_kShadowCamera.m_spCameraRoot)->m_kLocalPosition = kPosition;
                g_pWorldController->m_kShadowCamera.m_spCameraRoot->Update(0.0f, false, true);
                g_pWorldController->m_kWorldCamera.m_spCameraRoot->Update(0.0f, false, true);
                g_pWorldController->m_kArmCamera.m_spCameraRoot->Update(0.0f, false, true);

                NiPoint3 kTarget;
                kTarget = *m_pMobileActor->GetReferencePosition();
                kTarget.z += fHeight;
                ((TrackingCamera*)m_iUnknownFC)->LookAt(kTarget, g_kVfxUpAxis);
                if (g_pWorldController->m_pShadowManager && g_pWorldController->m_pShadowManager->UsesRealtimeShadows()) {
                    ((NodeTransform*)(NiCamera*)g_pWorldController->m_kShadowCamera.m_kCameraData.GetCamera())
                        ->SetLocalRotation(NODE_TRANSFORM(m_iUnknownFC)->GetLocalRotation());
                }
                ((NodeTransform*)(NiCamera*)g_pWorldController->m_kArmCamera.m_kCameraData.GetCamera())
                    ->SetLocalRotation(NODE_TRANSFORM(m_iUnknownFC)->GetLocalRotation());
                ((NiCamera*)m_iUnknownFC)->Update(0.0f, false, true);
                return;
            }
            ((CameraOrbit*)this)->ClipOffset(kPosition, &kOffset);
        }
        ApplyOffset(kPosition, kOffset);
    } else {
        kPosition = NODE_TRANSFORM(m_pFirstPersonHeadCameraNode)->m_kWorldPosition;
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SNEAKING)) {
            // The head and the first-person body both move down when sneaking.
            float fHeight = PlayerRaceHeight();
            kPosition.z -= g_pWorldController->GetGameSettingValue(GMST_i1stPersonSneakDelta) * fHeight;
            NiNode* pBody = g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->m_spSceneNode.m_pObject;
            if (pBody) {
                NiPoint3 kBodyPosition;
                kBodyPosition = NODE_TRANSFORM(pBody)->m_kLocalPosition;
                kBodyPosition.z -= g_pWorldController->GetGameSettingValue(GMST_i1stPersonSneakDelta) * fHeight;
                NODE_TRANSFORM(pBody)->m_kLocalPosition = kBodyPosition;
                pBody->Update(0.0f, false, true);
            }
        }
    }
    NODE_TRANSFORM(g_pWorldController->m_kWorldCamera.m_spCameraRoot)->m_kLocalPosition = kPosition;
    NODE_TRANSFORM(g_pWorldController->m_kArmCamera.m_spCameraRoot)->m_kLocalPosition = kPosition;
    NODE_TRANSFORM(g_pWorldController->m_kShadowCamera.m_spCameraRoot)->m_kLocalPosition = kPosition;
}
