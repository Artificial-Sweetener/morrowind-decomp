// TES3::AIPackage: how a follower walks after the actor it follows.
#include <float.h>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/combat_session.h>
#include <game/mobile.h>

static inline bool IsSamePoint(const NiPoint3& kFirst, const NiPoint3& kSecond) {
    bool bSame = false;
    if ((int)kFirst.x == (int)kSecond.x && (int)kFirst.y == (int)kSecond.y && (int)kFirst.z == (int)kSecond.z) bSame = true;
    return bSame;
}

static inline void StopVelocity(MobileActor* pActor) {
    if (!pActor->GetActorBit(9)) pActor->SetInstantVelocity(NiPoint3::ZERO);
}

static inline void SetMovementBit(MobileActor* pActor, int iBit) {
    pActor->m_usMovementFlags |= 1 << iBit;
}

static inline void ClearMovementBit(MobileActor* pActor, int iBit) {
    pActor->m_usMovementFlags &= ~(1 << iBit);
}

static inline void ClearPoints(std::list<WorldPoint>& rkPoints) {
    rkPoints.clear();
}

// Beyond this distance from the leader the follower runs.
static inline float GetRunDistance(AIPackageFollow* pPackage) {
    return pPackage->m_fDistance + 384.0f;
}

// Walks towards the target position, or stops near the leader or at the point to stay at.
// Returns true when there is nothing left to walk or turn to.
bool AIPackageFollow::WalkToTarget() {   // 0x00535b30
    if (m_kTargetPosition.x == FLT_MAX) {
        StopVelocity(m_pOwningActor);
        m_pOwningActor->ClearMovementFlags();
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        m_bMoving = false;
        return true;
    }
    if (m_pOwningActor->m_kActionData.m_kWalkDestination.x != m_kTargetPosition.x
        || m_pOwningActor->m_kActionData.m_kWalkDestination.y != m_kTargetPosition.y
        || m_pOwningActor->m_kActionData.m_kWalkDestination.z != m_kTargetPosition.z) {
        m_pOwningActor->m_kActionData.m_kWalkDestination = m_kTargetPosition;
    }
    bool bMoreToGo = true;
    bool bLast = false;
    NiPoint3 kPosition = *m_pOwningActor->GetReferencePosition();
    if (m_kStayPoint.x != FLT_MAX) {
        Cell* pCell = m_pDestinationCell;
        if (pCell) {
            if (m_pOwningActor->GetCell() == pCell) {
                bLast = IsSamePoint(m_kStayPoint, m_kTargetPosition);
                if (bLast) bMoreToGo = false;
            }
        } else {
            bLast = IsSamePoint(m_kStayPoint, m_kTargetPosition);
            if (bLast) {
                bMoreToGo = false;
            } else if (GetPointDistance(&kPosition, &m_kStayPoint) < 384.0f) {
                m_kTargetPosition = m_kStayPoint;
                bLast = true;
                bMoreToGo = false;
            }
        }
    }
    NiPoint3 kLeader = *m_pTargetActor->GetReferencePosition();
    if (m_kPoints.size() <= 1 && m_pOwningActor->GetAnimationController()->TurnToward(&kPosition, &kLeader, false)) {
        bMoreToGo = false;
    }
    if (m_bMoving && m_pOwningActor->GetAnimationController()->TurnToward(&kPosition, &m_kTargetPosition, bMoreToGo)) {
        m_bMoving = false;
        if (!bMoreToGo) {
            ClearPoints(m_kPoints);
            StopVelocity(m_pOwningActor);
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
            if (!m_pOwningActor->TurnTowards(&kLeader, 15.0f, false)) return false;
            m_pOwningActor->ClearMovementFlags();
            if (bLast) m_bDone = true;
        }
    }
    if (m_bMoving) {
        float fNear = m_fDistance + 128.0f;
        float fDistance;
        if (!m_pOwningActor->GetMovementBit(MOVEMENT_BIT_FLYING) && !m_pOwningActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)
            && !m_pTargetActor->GetMovementBit(MOVEMENT_BIT_FLYING) && !m_pTargetActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
            fDistance = GetDistanceToActorBounds(m_pOwningActor, m_pTargetActor, 1);
        } else {
            fDistance = GetDistanceToActorBounds(m_pOwningActor, m_pTargetActor, 0);
        }
        if (fDistance > fNear) {
            NiPoint3* pTarget = &m_kTargetPosition;
            m_pOwningActor->GetAnimationController()->StopTurning();
            m_pOwningActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
            if (m_pOwningActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_FLEE) return false;
            if (m_pOwningActor->WalkTo(pTarget)) {
                m_bMoving = false;
                if (m_pOwningActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_FLEE) {
                    StopVelocity(m_pOwningActor);
                    m_pOwningActor->ClearMovementFlags();
                    m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                }
                ClearPoints(m_kPoints);
                return true;
            }
            float fFar = GetRunDistance(this);
            if (fDistance > fFar
                || (m_pOwningActor->GetPrevMovementBit(MOVEMENT_BIT_RUNNING) && fFar * 0.8f < fDistance)) {
                SetMovementBit(m_pOwningActor, MOVEMENT_BIT_RUNNING);
            } else {
                m_pOwningActor->GetAnimationController()->SetApproachSpeed(fDistance - fNear);
                SetMovementBit(m_pOwningActor, MOVEMENT_BIT_WALKING);
                ClearMovementBit(m_pOwningActor, MOVEMENT_BIT_RUNNING);
            }
            if (m_pOwningActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) m_pOwningActor->AdjustHeightTo(pTarget);
            if (!m_pOwningActor->TurnTowards(pTarget, 15.0f, false)) return false;
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            return false;
        }
        StopVelocity(m_pOwningActor);
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        if (!m_pOwningActor->TurnTowards(m_pTargetActor->GetReferencePosition(), 15.0f, false)) return false;
        m_pOwningActor->ClearMovementFlags();
        ClearPoints(m_kPoints);
        m_bMoving = false;
    }
    return true;
}
