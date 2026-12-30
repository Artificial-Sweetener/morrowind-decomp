// PlayerAnimationController: toggling the point of view and holding it for vanity mode.
#include <game/actor_animation_controller.h>
#include <game/body_part_manager.h>
#include <game/fader.h>
#include <game/hand_vfx_queues.h>
#include <game/input_controller.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/node_rotation.h>
#include <game/reference.h>
#include <game/shadow_manager.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>

extern bool g_bPOVHeld;                    // 0x007d00c4
extern float g_fPOVHoldTime;               // 0x007d00cc
extern bool g_bPOVStartedInFirstPerson;    // 0x007d00d0

// The no-argument wrapper for MobilePlayer::ReattachSceneLight(false).
struct PlayerSceneLight {
    void Reattach();                       // 0x0056bb30
};

struct CameraSceneObject {
    bool IsKindOf(const NiRTTI* pRTTI) const; // 0x004113d0
};

static inline NiNode* GetNode(NiAVObject* pObject) {
    return pObject ? (((CameraSceneObject*)pObject)->IsKindOf(&NiNode::m_RTTI) ? (NiNode*)pObject : 0) : 0;
}

static inline void SetFOV(WorldControllerRenderCamera::CameraData& kCamera, float fDegrees) {
    kCamera.m_fFOVDegrees = fDegrees;
    kCamera.UpdateFrustum();
}

// Restoration passes the address of the rotation slot to NiMatrix3::Assign.
static inline NiMatrix3* RotationSlot(NiCamera* pCamera) {
    return (NiMatrix3*)&((NodeRotationView*)pCamera)->m_pLocalRotation;
}

static inline void SaveCamera(int& iCamera, WorldControllerRenderCamera::CameraData& kData) {
    iCamera = (int)(NiCamera*)kData.GetCamera();
}
static inline void SaveView(int& iCamera, WorldControllerRenderCamera& kCamera) {
    SaveCamera(iCamera, kCamera.m_kCameraData);
}
static inline void ApplyRotation(WorldControllerRenderCamera::CameraData& kData, const NiMatrix3& kRotation) {
    RotationSlot(kData.GetCamera())->Assign(kRotation);
}
static inline void RestoreRotation(WorldControllerRenderCamera& kCamera, const NiMatrix3& kRotation) {
    ApplyRotation(kCamera.m_kCameraData, kRotation);
}
static inline Reference* GetFirstPerson(MobilePlayer* pPlayer) {
    return pPlayer->m_pFirstPersonReference;
}

static inline void MoveHandEffects(std::deque<VisualEffect*>& kEffects, NiNode* pHand) {
    if (pHand) {
        std::deque<VisualEffect*>::iterator it;
        for (it = kEffects.begin(); it != kEffects.end(); ++it) {
            (*it)->m_pTargetObject = pHand;
        }
    }
}

static inline void MoveHandEffects(std::deque<VisualEffect*>& kEffects, Reference* pRef, int iNode) {
    NiNode* pHand = ((BodyPartManager*)pRef->GetAttachedBodyPartManager())->GetAttachNode(iNode);
    MoveHandEffects(kEffects, pHand);
}

void PlayerAnimationController::UpdateCameraMode() {   // 0x00542570
    MobilePlayer* pPlayer = (MobilePlayer*)m_pMobileActor;
    if (!pPlayer->m_bViewSwitchDisabled) {
        if (m_iVanityCameraEnabled) {
            if (m_iVanityCameraEnabled == 1 && !pPlayer->m_bControlsDisabled &&
                g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_DOWN_THIS_FRAME)) {
                pPlayer->SetVanityState(0);
                m_ucSwitchPOVMode = !m_ucSwitchPOVMode;
            } else if (!m_bIs3rdPerson) m_ucSwitchPOVMode = 1;
        } else if (IsDyingOrDead(pPlayer)) {
            if (!m_bIs3rdPerson) m_ucSwitchPOVMode = 1;
        } else if (!pPlayer->m_bControlsDisabled) {
            if (g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_DOWN_THIS_FRAME) ||
                g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_IS_DOWN)) {
                if (!g_fPOVHoldTime) g_bPOVStartedInFirstPerson = !m_bIs3rdPerson;
                if (g_fPOVHoldTime > 0.25f) {
                    g_bPOVHeld = true;
                    if (!m_bIs3rdPerson) m_ucSwitchPOVMode = 1;
                } else {
                    g_fPOVHoldTime = (float)((double)g_pWorldController->m_fDeltaTime + g_fPOVHoldTime);
                }
            } else if (g_bPOVHeld &&
                       !g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_DOWN_THIS_FRAME) &&
                       !g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_IS_DOWN)) {
                if (g_bPOVStartedInFirstPerson && m_bIs3rdPerson) m_ucSwitchPOVMode = 1;
                g_fPOVHoldTime = 0.0f;
                g_bPOVHeld = false;
            } else if (g_pWorldController->m_pInputController->KeybindTest(ACTION_TOGGLE_POV, KEY_UP_THIS_FRAME)) {
                if (!g_bPOVHeld || (g_bPOVStartedInFirstPerson && m_bIs3rdPerson)) m_ucSwitchPOVMode = 1;
                g_fPOVHoldTime = 0.0f;
                g_bPOVHeld = false;
            }
        }
    }

    if ((m_iVanityCameraEnabled || g_bPOVHeld) && !(NiCamera*)m_iUnknownFC) {
        SaveView(m_iUnknownFC, g_pWorldController->m_kWorldCamera);
        // The camera slot is read through a pointer when saving the rotation.
        NodeRotationView* pView = (NodeRotationView*)m_iUnknownFC;
        *(NiMatrix3*)m_pad100 = *pView->m_pLocalRotation;
        *(float*)&m_iUnknownF4 = m_pMobileActor->m_fHeight * 0.25f;
    } else if (!m_iVanityCameraEnabled && !g_bPOVHeld && (NiCamera*)m_iUnknownFC) {
        if (g_pWorldController->m_pShadowManager && g_pWorldController->m_pShadowManager->UsesRealtimeShadows()) {
            RestoreRotation(g_pWorldController->m_kShadowCamera, *(NiMatrix3*)m_pad100);
        }
        RotationSlot(g_pWorldController->m_kArmCamera.m_kCameraData.GetCamera())->Assign(*(NiMatrix3*)m_pad100);
        RotationSlot((NiCamera*)m_iUnknownFC)->Assign(*(NiMatrix3*)m_pad100);
        m_iUnknownFC = 0;
    }

    if (!m_ucSwitchPOVMode) return;
    AnimationData* pAnimation = pPlayer->GetAnimationAttachment();
    bool bAttacking = false;
    if (m_ucSwitchPOVMode == 1) {
        if (pPlayer->IsKnockedDown() || pPlayer->IsKnockedOut()) return;
        if (!IsDyingOrDead(pPlayer)) {
            for (int i = 0; i < ANIM_PART_COUNT; i++) {
                if ((unsigned char)pAnimation->m_acCurrentAnimGroup[i] > 0x7F) bAttacking = true;
            }
            if (bAttacking) return;
        }
    }

    m_ucSwitchPOVMode = 0;
    NiNode* pFirstPerson = GetNode(GetFirstPerson(pPlayer)->m_spSceneNode);
    if (m_bIs3rdPerson) {
        m_bIs3rdPerson = false;
        *(NiPoint3*)m_afCameraOffset = NiPoint3::ZERO;
        pPlayer->m_pReference->m_spSceneNode->SetAppCulled(true);
        pFirstPerson->SetAppCulled(false);
        if (pPlayer->GetFlagWerewolf()) {
            SetFOV(g_pWorldController->m_kWorldCamera.m_kCameraData, (float)g_pWorldController->m_uiWerewolfFOV);
            SetFOV(g_pWorldController->m_kShadowCamera.m_kCameraData, (float)g_pWorldController->m_uiWerewolfFOV);
            g_pWorldController->m_pWerewolfFader->UpdateMaterialProperty(1.0f);
            g_pWorldController->m_pSunglareFader->Deactivate();
            g_pWorldController->m_pWerewolfFader->Activate();
        } else {
            SetFOV(g_pWorldController->m_kShadowCamera.m_kCameraData, 75.0f);
            SetFOV(g_pWorldController->m_kWorldCamera.m_kCameraData, 75.0f);
            g_pWorldController->m_pSunglareFader->Activate();
            g_pWorldController->m_pWerewolfFader->Deactivate();
        }

        NiNode* pRight = ((BodyPartManager*)GetFirstPerson(g_pWorldController->GetMobilePlayer())
                              ->GetAttachedBodyPartManager())->GetAttachNode(ATTACH_NODE_RIGHT_HAND);
        MoveHandEffects(HandVFXQueues::ms_kRight, pRight);
        NiNode* pLeft = ((BodyPartManager*)GetFirstPerson(g_pWorldController->GetMobilePlayer())
                             ->GetAttachedBodyPartManager())->GetAttachNode(ATTACH_NODE_LEFT_HAND);
        MoveHandEffects(HandVFXQueues::ms_kLeft, pLeft);
    } else {
        static const float fDistance = 180.0f;
        m_afCameraOffset[1] = -fDistance;
        m_bIs3rdPerson = true;
        pPlayer->m_pReference->m_spSceneNode->SetAppCulled(false);
        pFirstPerson->SetAppCulled(true);
        SetFOV(g_pWorldController->m_kShadowCamera.m_kCameraData, 75.0f);
        SetFOV(g_pWorldController->m_kWorldCamera.m_kCameraData, 75.0f);
        g_pWorldController->m_pSunglareFader->Activate();
        g_pWorldController->m_pWerewolfFader->Deactivate();

        MoveHandEffects(HandVFXQueues::ms_kRight, m_pMobileActor->m_pReference, ATTACH_NODE_RIGHT_HAND);
        MoveHandEffects(HandVFXQueues::ms_kLeft, m_pMobileActor->m_pReference, ATTACH_NODE_LEFT_HAND);
    }

    if (pPlayer->m_kActionData.m_pNockedProjectile) {
        pPlayer->ResolveArrowBone();
        NiNode* pArrowBone = pPlayer->m_pArrowBone;
        if (pArrowBone) {
            pArrowBone->AttachChild(pPlayer->m_kActionData.m_pNockedProjectile->m_pReference->GetSceneGraphNode(), true);
            pArrowBone->UpdateProperties();
            pArrowBone->UpdateEffects();
        }
    }
    g_pWorldController->SetCursorHidden(m_bIs3rdPerson);
    RefreshAnimationData();
    pPlayer->ResolveArrowBone();
    ((PlayerSceneLight*)pPlayer)->Reattach();
}
