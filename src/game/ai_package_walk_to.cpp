// TES3::AIPackage: how travelling, escorting and wandering actors walk to their target.
// All return true once there, or with nowhere to go (FLT_MAX in x).
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_position.h>
#include <game/combat_session.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/vector3.h>

static inline bool IsSamePoint(const NiPoint3& kFirst, const NiPoint3& kSecond) {
    return (int)kFirst.x == (int)kSecond.x && (int)kFirst.y == (int)kSecond.y && (int)kFirst.z == (int)kSecond.z;
}

static inline bool IsInDestinationCell(AIPackage* pPackage) {
    Cell* pCell = pPackage->m_pDestinationCell;
    return !pCell || pPackage->m_pOwningActor->GetCell() == pCell;
}

float __cdecl GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);   // 0x0053ad70

// The package is done at the last point, the destination.
bool AIPackageTravel::WalkToTarget() {   // 0x00534740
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
        NiPoint3& kEnd = m_kStayPoint;
        bool bLast = false;
        if ((int)kEnd.x == (int)kTarget.x && (int)kEnd.y == (int)kTarget.y && (int)kEnd.z == (int)kTarget.z) bLast = true;
        bool bFarFromEnd = true;
        NiPoint3 kPosition = *m_pOwningActor->GetReferencePosition();
        if (bLast || GetDistance(&kPosition, &kEnd) < 384.0f) bFarFromEnd = false;
        if (m_pOwningActor->GetAnimationController()->TurnToward(&kPosition, &kTarget, bFarFromEnd)) {
            m_bMoving = false;
            if (bLast) {
                m_pOwningActor->ClearMovementFlags();
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                m_bDone = true;
            }
        }
        if (m_bMoving) {
            if (m_pOwningActor->WalkTo(&kTarget)) {
                m_bMoving = false;
                if (bLast) {
                    m_pOwningActor->ClearMovementFlags();
                    m_bDone = true;
                }
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                return true;
            }
            if (!m_pOwningActor->TurnTowards(&kTarget, 15.0f, false)) return false;
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            return false;
        }
    }
    return true;
}

// Waits while the escorted actor is more than 384 units behind, and goes on
// once it is within 192.
bool AIPackageEscort::WalkToTarget() {   // 0x00534b40
    float fBehind = GetDistanceToActorBounds(m_pOwningActor, m_pTargetActor, 1);
    if (fBehind > 384.0f) {
        m_pOwningActor->GetAnimationController()->PlayIdle(2, true);
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WAIT;
        return false;
    }
    m_pOwningActor->GetAnimationController()->StopTurning();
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
        bool bMoreToGo = true;
        if (IsSamePoint(m_kStayPoint, kTarget) && IsInDestinationCell(this)) bMoreToGo = false;
        if (m_pOwningActor->GetAnimationController()->TurnToward(m_pOwningActor->GetReferencePosition(), &kTarget, bMoreToGo)) {
            m_bMoving = false;
            if (!bMoreToGo) {
                m_pOwningActor->ClearMovementFlags();
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                m_bDone = true;
            }
        }
        if (m_bMoving) {
            if (m_pOwningActor->WalkTo(&kTarget)) {
                m_bMoving = false;
                if (!bMoreToGo) {
                    m_pOwningActor->ClearMovementFlags();
                    m_bDone = true;
                }
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                return true;
            }
            if (!m_pOwningActor->TurnTowards(&kTarget, 15.0f, false)) return false;
            if (m_pOwningActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_WAIT || fBehind < 192.0f) {
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            }
            return false;
        }
    }
    return true;
}

static inline Object* GetBaseObject(Reference* pReference) { return pReference->m_pBaseObject; }

static inline bool IsSameRoundedPoint(const NiPoint3& kFirst, const NiPoint3& kSecond) {
    bool bSame = false;
    int iFirstX = (int)kFirst.x;
    int iSecondX = (int)kSecond.x;
    int iFirstY = (int)kFirst.y;
    int iSecondY = (int)kSecond.y;
    int iFirstZ = (int)kFirst.z;
    int iSecondZ = (int)kSecond.z;
    if (iFirstX == iSecondX && iFirstY == iSecondY && iFirstZ == iSecondZ) bSame = true;
    return bSame;
}

static inline void ClearPath(AIPath* pPath) {
    if (pPath) pPath->m_kPoints.clear();
}

static inline void SetMoving(AIPackage* pPackage, bool bMoving) { pPackage->m_bMoving = bMoving; }

// Gives up the target when the actor is too far from its start, when the path leads into a
// door, or, without a path, when anything is in the way. Returns true when there is nothing
// left to walk or turn to; FLT_MAX in x means there is nowhere to go.
bool AIPackageWander::WalkToTarget() {   // 0x005333b0
    if (*(int*)&m_kTargetPosition.x == 0x7F7FFFFF) {
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        SetMoving(this, false);
    } else {
        NiPoint3& kTarget = m_kTargetPosition;
        bool bLast = IsSameRoundedPoint(m_kStayPoint, kTarget);
        bool bMoreToGo = true;
        if (m_pOwningActor->m_kActionData.m_kWalkDestination.x != kTarget.x
            || m_pOwningActor->m_kActionData.m_kWalkDestination.y != kTarget.y
            || m_pOwningActor->m_kActionData.m_kWalkDestination.z != kTarget.z) {
            m_pOwningActor->m_kActionData.m_kWalkDestination = kTarget;
        }
        if (bLast) bMoreToGo = false;
        NiPoint3* pStart = m_pStartPosition;
        Vector3 kStart = GetPointOrOrigin(pStart);
        NiPoint3 kPosition = *m_pOwningActor->GetReferencePosition();
        float fDistance = GetPointDistance((NiPoint3*)&kStart, &kPosition);
        if (m_pOwningActor->GetMovementBit(MOVEMENT_BIT_FLYING)) {
            fDistance -= GetHeightDifference((NiPoint3*)&kStart, &kPosition);
        }
        if (fDistance >= (unsigned int)m_iDistance && !IsSameRoundedPoint(*(NiPoint3*)&kStart, m_kStayPoint)) {
            SetMoving(this, false);
            ClearPath(m_pPath);
            m_pOwningActor->ClearMovementFlags();
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
            return true;
        }
        if (m_pOwningActor->GetAnimationController()->TurnToward(&kPosition, &kTarget, bMoreToGo)) {
            SetMoving(this, false);
            if (!bMoreToGo) {
                ClearPath(m_pPath);
                m_pOwningActor->ClearMovementFlags();
                m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_UNDECIDED);
            }
        }
        if (m_bMoving) {
            if (m_cUnknown04 && m_pOwningActor->WalkTo(&kTarget)) {
                SetMoving(this, false);
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                return true;
            }
            if (m_cUnknown04 && m_pOwningActor->m_cUnknown226) {
                Collision kCollision = m_pOwningActor->GetLastCollision();
                if (kCollision.m_pColliderRef
                    && GetBaseObject(kCollision.m_pColliderRef)->m_kObjectType.Get() == OBJECT_TYPE_DOOR) {
                    SetMoving(this, false);
                    m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_UNDECIDED);
                    return true;
                }
            }
            if (!m_cUnknown04 && (m_pOwningActor->m_cUnknown226 || m_pOwningActor->m_sBlockingCollisions)) {
                SetMoving(this, false);
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                return true;
            }
            if (!m_pOwningActor->TurnTowards(&kTarget, 15.0f, false)) return false;
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            return false;
        }
    }
    return true;
}
