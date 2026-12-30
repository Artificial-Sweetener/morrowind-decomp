// MobileActor: turning, with the animation controller following.
#include <math.h>
#include <game/ai_behavior.h>
#include <game/mobile_active.h>
#include <game/ni_matrix.h>

static inline unsigned short GetMovementFlags(const MobileObject* pMobile) { return pMobile->m_usMovementFlags; }
static inline void SetMovementFlags(MobileObject* pMobile, unsigned short usFlags) { pMobile->m_usMovementFlags = usFlags; }

void MobileActor::SetFacing(float fFacing) {
    MobileObject::SetFacing(fFacing);
    if (IsActiveInline() && !IsDyingOrDeadAnim() && m_pActorAnimationController)
        m_pActorAnimationController->VirtualSlot0C();
}

NiMatrix3 MobileActor::GetOrientation() {
    if (IsActiveInline() && !IsDyingOrDeadAnim() && m_pActorAnimationController)
        return m_pActorAnimationController->ActorAnimationController::GetRotation();
    return g_kDefaultOrientation;
}

#define DEG_TO_RAD 0.017453292f
#define ABS(f) ((float)fabs(f))

// Turns towards a point by up to 15 degrees a call. Once the actor faces it,
// it goes back to what it was doing before.
void MobileActor::TurnToPoint(NiPoint3* pPoint) {   // 0x005265a0
    float fDegrees = GetViewToPointWithFacing(GetFacing(), pPoint);
    if (ABS(fDegrees) > 1.0f) {
        m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_11;
        if (fDegrees > 15.0f) {
            m_usMovementFlags |= MOVEMENT_TURN_RIGHT;
            MobileActor::SetFacing(GetFacing() + 15.0f * DEG_TO_RAD);
        } else if (fDegrees < -15.0f) {
            m_usMovementFlags |= MOVEMENT_TURN_LEFT;
            MobileActor::SetFacing(GetFacing() - 15.0f * DEG_TO_RAD);
        } else {
            MobileActor::SetFacing(fDegrees * DEG_TO_RAD + GetFacing());
        }
    } else {
        m_usMovementFlags = m_usPrevMovementFlags;
        m_kActionData.m_cAIBehaviorState = m_cPrevAIBehaviourState;
    }
}

// The same turn, but without the turning animation. The dying and the dead
// don't turn, nor does an actor whose wait at +0xC4 isn't over.
void MobileActor::TurnToFace(NiPoint3* pPoint) {   // 0x00526db0
    if (IsDyingOrDeadAnim()) return;
    if (m_fSteerAwayTime > 0.0f) return;
    float fDegrees = GetViewToPointWithFacing(GetFacing(), pPoint);
    if (ABS(fDegrees) > 1.0f) {
        if (fDegrees > 15.0f) {
            MobileActor::SetFacing(GetFacing() + 15.0f * DEG_TO_RAD);
        } else if (fDegrees < -15.0f) {
            MobileActor::SetFacing(GetFacing() - 15.0f * DEG_TO_RAD);
        } else {
            MobileActor::SetFacing(fDegrees * DEG_TO_RAD + GetFacing());
        }
    }
}

// Turns towards a point once it is more than fMaxAngle degrees off, and goes on
// until the actor faces it. False while a turn of 15 degrees wasn't enough.
// The four uses of the flags' getter and setter at the end are inline calls that
// use up the budget: the last IsDyingOrDeadAnim, in SetFacing, is a call.
bool MobileActor::KeepFacing(NiPoint3* pPoint, float fMaxAngle) {   // 0x005268f0
    bool bFacing = true;
    if (m_fSteerAwayTime > 0.0f) return bFacing;
    if (IsDyingOrDeadAnim()) return true;
    float fDegrees = GetViewToPointWithFacing(GetFacing(), pPoint);
    float fOff = ABS(fDegrees);
    bool bTurn = false;
    if (GetPrevMovementBit(MOVEMENT_BIT_TURN_RIGHT) || GetPrevMovementBit(MOVEMENT_BIT_TURN_LEFT) || fOff >= fMaxAngle) bTurn = true;   // was turning already
    if (fOff > 1.0f && bTurn) {
        if (fDegrees > 15.0f) {
            m_usMovementFlags |= MOVEMENT_TURN_RIGHT;
            MobileActor::SetFacing(GetFacing() + 15.0f * DEG_TO_RAD);
            bFacing = false;
        } else if (fDegrees < -15.0f) {
            m_usMovementFlags |= MOVEMENT_TURN_LEFT;
            MobileActor::SetFacing(GetFacing() - 15.0f * DEG_TO_RAD);
            bFacing = false;
        } else {
            MobileActor::SetFacing(fDegrees * DEG_TO_RAD + GetFacing());
        }
    }
    if (bFacing && ((GetMovementFlags(this) & MOVEMENT_TURN_LEFT) || (GetMovementFlags(this) & MOVEMENT_TURN_RIGHT))) {
        SetMovementFlags(this, GetMovementFlags(this) & ~(MOVEMENT_TURN_LEFT | MOVEMENT_TURN_RIGHT));
    }
    return bFacing;
}

static inline NiPoint3 Difference(const NiPoint3& a, const NiPoint3& b) {
    return NiPoint3(a.x - b.x, a.y - b.y, a.z - b.z);
}

// For relative turns, subtract the requested point from the reference position.
bool MobileActor::TurnTowards(const NiPoint3* pPoint, float fMaxStep, bool bFromReference) {   // 0x005266d0
    bool bFacing = true;
    if (m_fSteerAwayTime > 0.0f) return bFacing;
    if (IsDyingOrDead(this)) return true;

    NiPoint3 kTarget = NiPoint3::ZERO;
    if (bFromReference) kTarget = Difference(*GetReferencePosition(), *pPoint);
    else kTarget = *pPoint;

    float fDegrees = GetViewToPointWithFacing(GetFacing(), &kTarget);
    if (ABS(fDegrees) > 1.0f) {
        if (fDegrees > fMaxStep) {
            m_usMovementFlags |= MOVEMENT_TURN_RIGHT;
            fDegrees = fMaxStep * DEG_TO_RAD;
            fDegrees += GetFacing();
            MobileActor::SetFacing(fDegrees);
            bFacing = false;
        } else if (fDegrees < -fMaxStep) {
            m_usMovementFlags |= MOVEMENT_TURN_LEFT;
            fDegrees = fMaxStep * -DEG_TO_RAD;
            fDegrees += GetFacing();
            MobileActor::SetFacing(fDegrees);
            bFacing = false;
        } else {
            fDegrees *= DEG_TO_RAD;
            fDegrees += GetFacing();
            // The final step calls IsActive out of line and checks the attack state directly.
            MobileObject::SetFacing(fDegrees);
            if (IsActive() && !IsDyingOrDead(this) && m_pActorAnimationController)
                m_pActorAnimationController->VirtualSlot0C();
        }
    }
    if (bFacing && ((GetMovementFlags(this) & MOVEMENT_TURN_LEFT) || (GetMovementFlags(this) & MOVEMENT_TURN_RIGHT))) {
        SetMovementFlags(this, GetMovementFlags(this) & ~(MOVEMENT_TURN_LEFT | MOVEMENT_TURN_RIGHT));
    }
    return bFacing;
}
