// PlayerAnimationController: the camera mode and the body's rotation.
#include <game/actor_animation_controller.h>
#include <game/mobile.h>
#include <game/world_controller.h>

// Entering vanity mode remembers the view; leaving it restores that.
void PlayerAnimationController::SetVanityCameraState(int iState) {
    if (iState) m_bUnknownF0 = m_bIs3rdPerson;
    else m_ucSwitchPOVMode = !m_bUnknownF0;
    m_iVanityCameraEnabled = iState;
}

NiMatrix3* PlayerAnimationController::GetPlayerRotation(NiMatrix3* pResult) {
    if (!m_bAllowVerticalAirControl && g_pWorldController->m_bCollisionEnabled
        && !m_pMobileActor->GetMovementSwimming() && !m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FLYING)) {
        *pResult = m_kRotation;
        return pResult;
    }
    m_kRotation.Multiply(pResult, m_kUnknown70);
    return pResult;
}

// pResults[i] = kRotation * pPoints[i] + kTranslation. Working name.
void TransformPoints(const NiMatrix3& kRotation, const NiPoint3& kTranslation, unsigned int uiCount,
                     const NiPoint3* pPoints, NiPoint3* pResults);   // 0x006e8760

// How far the animation moved the player since the last call.
void PlayerAnimationController::GetMovementDelta(NiPoint3* pResult) {   // 0x00543aa0
    if (!m_ucUseAnimationDelta) {
        *pResult = NiPoint3::ZERO;
        return;
    }
    m_pAnimationData->GetMovementDelta(pResult, false, true);
    NiPoint3 kDelta;
    kDelta.x = pResult->x;
    kDelta.y = pResult->y;
    kDelta.z = pResult->z;
    TransformPoints(GetRotation(), NiPoint3::ZERO, 1, &kDelta, pResult);
}
