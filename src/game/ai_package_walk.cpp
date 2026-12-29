// TES3::AIPackage: walking to a point and ending a path.
#include <float.h>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/mobile.h>
#include <game/util.h>

bool AIPackage::IsRunning() {
    if (!m_bStarted && !m_bDone) {
        m_bFinalized = false;
        return false;
    }
    return true;
}

// FLT_MAX in x means there is nowhere to go. Returns true once there.
bool AIPackage::WalkToTarget() {
    if (*(int*)&m_kTargetPosition.x == 0x7F7FFFFF) {
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        m_bMoving = false;
    } else {
        NiPoint3& kTarget = m_kTargetPosition;
        if (m_pOwningActor->m_kActionData.m_kWalkDestination.x != kTarget.x
            || m_pOwningActor->m_kActionData.m_kWalkDestination.y != kTarget.y
            || m_pOwningActor->m_kActionData.m_kWalkDestination.z != kTarget.z) {
            m_pOwningActor->m_kActionData.m_kWalkDestination = kTarget;
        }
        if (m_pOwningActor->GetAnimationController()->TurnToward(m_pOwningActor->GetReferencePosition(), &kTarget, false)) {
            m_bMoving = false;
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        }
        if (m_bMoving) {
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            return false;
        }
    }
    return true;
}

void AIPackageWander::Finalize() {
    if (m_bFinalized) return;
    m_bFinalized = true;
    m_bMoving = false;
    if (m_pPath) {
        delete m_pPath;
        m_pPath = 0;
    }
    m_bUnknown4F = false;
    if (m_pOwningActor) {
        ActorAnimationController* pController = m_pOwningActor->GetAnimationController();
        if (pController) pController->StopTurning();
        m_pOwningActor->StopMoving();
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WAIT;
    }
    m_bDone = true;
    m_fStartGameHour = 0.0f;
}

// The signs are chosen at random also when the distance leaves no range.
void AIPackage::ChooseRandomTarget() {   // 0x005330a0
    int iRange = m_iDistance - 0x80;
    int iOffsetX = 0x80;
    int iOffsetY = 0x80;
    if (iRange != 0) {
        iOffsetX = TES3_Rand(0) % iRange + 0x80;
        iOffsetY = TES3_Rand(0) % iRange + 0x80;
    }
    int iRoll = TES3_Rand(0) % 100;
    if (iRoll < 25) {
        iOffsetX = -iOffsetX;
    } else if (iRoll < 50) {
        iOffsetY = -iOffsetY;
    } else if (iRoll < 75) {
        iOffsetX = -iOffsetX;
        iOffsetY = -iOffsetY;
    }
    m_pOwningActor->DriftWhileSwimming();
    m_pOwningActor->DriftWhileFlying();
    if (!m_pStartPosition) {
        m_kTargetPosition = *m_pOwningActor->GetReferencePosition();
    } else {
        m_kTargetPosition.x = m_pStartPosition->x;
        m_kTargetPosition.y = m_pStartPosition->y;
    }
    m_kTargetPosition.x += (float)iOffsetX;
    m_kTargetPosition.y += (float)iOffsetY;
    m_kTargetPosition.z = m_pOwningActor->m_kActionData.m_kWalkDestination.z;
    m_pOwningActor->m_kActionData.m_kWalkDestination = m_kTargetPosition;
}
