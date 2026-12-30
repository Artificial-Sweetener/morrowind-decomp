// Walking to the next point on a path, and steering around obstructions.
#include <float.h>
#include <string.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/combat_session.h>
#include <game/data_handler.h>
#include <game/mobile_active.h>
#include <game/mobile_actor_base.h>
#include <game/periodic_timers.h>
#include <game/world_controller.h>
#include <game/vector3.h>
#include <game/path_search.h>

static inline bool HasMovingPackage(MobileActor* pActor) {
    int iBehavior = pActor->m_kActionData.m_cAIBehaviorState;
    if (iBehavior == AI_BEHAVIOR_PURSUE || iBehavior == AI_BEHAVIOR_ATTACK || iBehavior == AI_BEHAVIOR_ALARMED)
        return false;
    AIPackage* pPackage = pActor->m_pAIPlanner->GetActivePackage();
    return pPackage && !pPackage->m_bDone && pPackage->m_cUnknown04;
}

static inline void MoveForward(MobileActor* pActor) {
    if (pActor->GetPrevMovementBit(MOVEMENT_BIT_RUNNING) || pActor->GetMovementBit(MOVEMENT_BIT_RUNNING))
        pActor->m_usMovementFlags |= MOVEMENT_RUNNING | MOVEMENT_FORWARD;
    else
        pActor->m_usMovementFlags = (pActor->m_usMovementFlags & ~MOVEMENT_RUNNING) | MOVEMENT_WALKING | MOVEMENT_FORWARD;
}

static inline const NiPoint3& AsPoint(const Vector3& kPoint) { return *(const NiPoint3*)&kPoint; }

static inline bool SeePoint(MobileActor* pActor, const NiPoint3* pTo, float fFrom, float fTo) {
    return CanSee(pActor->GetReferencePosition(), fFrom, pTo, fTo);
}

static inline NiPoint3& ScaleNormal(NiPoint3& kNormal, float fSpeed) {
    kNormal.x *= fSpeed;
    kNormal.y *= fSpeed;
    kNormal.z *= fSpeed;
    return kNormal;
}

static inline WorldPoint GetSteeringNormal(const Collision& kHit) {
    WorldPoint kNormal;
    kHit.m_kNormal.Unpack(kNormal);
    return kNormal;
}

// A plain position can be returned by value into the caller's temporary.
// The point and vector classes use the same three floats in this build.
struct WalkPosition {
    float x;
    float y;
    float z;
};

MW_ASSERT_SIZE(WalkPosition, 0xC);
MW_ASSERT_SIZE(NiPoint3, 0xC);
MW_ASSERT_SIZE(Vector3, 0xC);
MW_ASSERT_OFFSET(WalkPosition, x, 0);
MW_ASSERT_OFFSET(WalkPosition, y, 4);
MW_ASSERT_OFFSET(WalkPosition, z, 8);
MW_ASSERT_OFFSET(NiPoint3, x, 0);
MW_ASSERT_OFFSET(NiPoint3, y, 4);
MW_ASSERT_OFFSET(NiPoint3, z, 8);
MW_ASSERT_OFFSET(Vector3, x, 0);
MW_ASSERT_OFFSET(Vector3, y, 4);
MW_ASSERT_OFFSET(Vector3, z, 8);

static inline WalkPosition GetWalkPosition(const NiPoint3& kPoint) {
    WalkPosition kResult;
    memcpy(&kResult, &kPoint, sizeof(kResult));
    return kResult;
}

bool MobileActor::WalkTo(NiPoint3* pPoint) {   // 0x00547e30
    if (!IsActiveInline() || !IsNotKnockedDownOrOut() || IsDyingOrDeadAnim()) return false;
    if (pPoint->x == NiPoint3::ZERO.x && pPoint->y == NiPoint3::ZERO.y && pPoint->z == NiPoint3::ZERO.z)
        return false;
    bool bBlocked = false;
    bool bObject = false;
    if (m_sBlockingCollisions) bBlocked = true;
    else if (GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) bObject = true;
    else if (CanTravelOn(this)) {
        m_cUnknown226 = 0;
        return false;
    }

    // Replan once from the last obstruction before trying to steer around it.
    Collision kHit = GetLastCollision();
    if ((bBlocked || bObject) && !kHit.m_bValid) {
        m_cUnknown226 = 0;
        return false;
    }
    if (GetMovementBit(MOVEMENT_BIT_BACK)) return false;
    if (((Actor*)m_pReference->m_pBaseObject)->CanWalk() || ((Actor*)m_pReference->m_pBaseObject)->CanFly()) {
        if ((unsigned char)m_cUnknown226 < 1) {
            m_cUnknown226++;
            if (m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_FLEE) {
                int iBehavior = m_kActionData.m_cAIBehaviorState;
                if (iBehavior == AI_BEHAVIOR_PURSUE) goto reached;
                if (!HasMovingPackage(this)) {
                    PathGrid* pGrid = GetCell()->GetPathGrid();
                    if (pGrid && pGrid->m_usNodeCount) {
                        MobileActor* pTarget = 0;
                        AIPackage* pPackage = m_pAIPlanner->GetActivePackage();
                        if (pPackage && !pPackage->m_bDone && pPackage->m_iPackageType == AI_PACKAGE_FOLLOW)
                            pTarget = pPackage->m_pTargetActor;
                        if (GetFlagInCombat()) pTarget = m_kActionData.m_pTarget;
                        m_cUnknown226 = 0;
                        StopMoving();
                        if (!GetActorBit(9)) SetInstantVelocity(NiPoint3::ZERO);
                        if (pTarget) {
                            if (CanReachActor(this, pTarget, 0.0f)) return false;
                            StartPathToActor(pTarget);
                        } else {
                            StartPathTo(*pPoint);
                        }
                        if (m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_FLEE) goto reached;
                    }
                }
            }
        }
    }
    goto steer;
reached:
    return true;
steer:
    if ((unsigned char)m_cUnknown226 < 1) m_cUnknown226++;
    NiPoint3 kPosition;
    kPosition = *GetReferencePosition();
    // The counter advances on timed retries, then on each change of heading.
    if (kHit.m_bValid) {
        if ((unsigned char)m_cUnknown226 < 8) {
            if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
            if (!GetMovementBit(MOVEMENT_BIT_FLYING)) {
                if (m_fSteerAwayTime > 0.0f) return false;
                SteerAlong(GetSteeringNormal(kHit));
                kHit.m_ucProcessingState = COLLISION_STATE_NONE;
                return false;
            }
            if (!g_pDataHandler->m_pCurrentInteriorCell) {
                float fHeight = 0.0f;
                g_pDataHandler->GetLandHeightAtPosition(&kPosition, &fHeight);
                if (fHeight < 0.0f) fHeight = 0.0f;
                if (kHit.m_pColliderRef) {
                    NiPoint3 kMax;
                    fHeight += kHit.m_pColliderRef->GetBoundingBoxMax(&kMax)->z;
                }
                float fAltitude = GetHeight() + fHeight;
                if (fAltitude > m_kActionData.m_kWalkDestination.z)
                    m_kActionData.m_kWalkDestination.z = fAltitude;
                NiPoint3 kNormal;
                kNormal = NiPoint3::ZERO;
                float fTime = g_pWorldController->m_fDeltaTime;
                float fMultiplier = GetAnimationController()->m_fSpeedMultiplier;
                float fSpeed = GetCurrentMoveSpeed(this) * fMultiplier * fTime;
                if (!kHit.m_pColliderRef) g_pDataHandler->GetLandNormalAtPosition(&kPosition, &kNormal);
                else kNormal = GetSteeringNormal(kHit);
                UpdateInstantVelocity(ScaleNormal(kNormal, fSpeed));
                m_fSteerAwayTime = 1.0f;
            } else {
                m_cUnknown226 = 10;
            }
            kHit.m_ucProcessingState = COLLISION_STATE_NONE;
            return false;
        }
        if (GetMovementBit(MOVEMENT_BIT_FLYING) && (unsigned char)m_cUnknown226 < 18) {
            if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
            if (m_fSteerAwayTime > 0.0f) return false;
            SteerAlong(GetSteeringNormal(kHit));
            kHit.m_ucProcessingState = COLLISION_STATE_NONE;
            return false;
        }
        if ((unsigned char)m_cUnknown226 < 10) {
            if (m_fSteerAwayTime > 0.0f) return false;
            m_cUnknown226++;
            TurnTowards(pPoint, 45.0f, true);
            m_fSteerAwayTime = 1.0f;
            return false;
        }
        if ((unsigned char)m_cUnknown226 < 12) {
            if (m_fSteerAwayTime > 0.0f) return false;
            m_cUnknown226++;
            SetFacing(GetFacing() * 1.5f);
            m_fSteerAwayTime = 1.0f;
            return false;
        }
        if ((unsigned char)m_cUnknown226 < 14) {
            if (m_fSteerAwayTime > 0.0f) return false;
            m_cUnknown226++;
            SetFacing(GetFacing() * 0.5f);
            m_fSteerAwayTime = 1.0f;
            return false;
        }
    } else {
        if (IsAboveWaterSurface(this)) return false;
        if (!GetMovementBit(MOVEMENT_BIT_FLYING)) {
            if ((unsigned char)m_cUnknown226 < 3) {
                if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
                if (m_fSteerAwayTime <= 0.0f) {
                    TurnTowards(pPoint, 45.0f, true);
                    m_fSteerAwayTime = 0.5f;
                }
                MoveForward(this);
                return false;
            }
        } else if ((unsigned char)m_cUnknown226 < 10) {
            if (!g_pDataHandler->m_pCurrentInteriorCell) {
                if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
                float fHeight = 0.0f;
                g_pDataHandler->GetLandHeightAtPosition(&kPosition, &fHeight);
                if (fHeight < 0.0f) fHeight = 0.0f;
                float fAltitude = GetHeight() + fHeight;
                if (fAltitude > m_kActionData.m_kWalkDestination.z)
                    m_kActionData.m_kWalkDestination.z = fAltitude;
                NiPoint3 kNormal;
                kNormal = NiPoint3::ZERO;
                float fTime = g_pWorldController->m_fDeltaTime;
                float fMultiplier = GetAnimationController()->m_fSpeedMultiplier;
                float fSpeed = GetCurrentMoveSpeed(this) * fMultiplier * fTime;
                g_pDataHandler->GetLandNormalAtPosition(&kPosition, &kNormal);
                UpdateInstantVelocity(ScaleNormal(kNormal, fSpeed));
                m_fSteerAwayTime = 1.0f;
                return false;
            } else {
                m_cUnknown226 = 10;
                return false;
            }
        }
        if (!GetMovementBit(MOVEMENT_BIT_FLYING) && !GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
            if ((unsigned char)m_cUnknown226 < 4) {
                if (m_fSteerAwayTime > 0.0f) return false;
                m_cUnknown226++;
                SetFacing(GetFacing() * 1.5f);
                m_fSteerAwayTime = 1.0f;
                MoveForward(this);
                return false;
            }
            if ((unsigned char)m_cUnknown226 < 5) {
                if (m_fSteerAwayTime > 0.0f) return false;
                m_cUnknown226++;
                SetFacing(GetFacing() * 0.5f);
                m_fSteerAwayTime = 1.0f;
                MoveForward(this);
                return false;
            }
            if ((unsigned char)m_cUnknown226 < 6) {
                if (m_fSteerAwayTime > 0.0f) return false;
                m_cUnknown226++;
                ChooseRandomDestination();
                m_fSteerAwayTime = 0.5f;
                return false;
            }
        } else {
            if ((unsigned char)m_cUnknown226 < 16) {
                if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
                TurnTowards(pPoint, 15.0f, true);
                m_fSteerAwayTime = 0.25f;
                MoveForward(this);
                return false;
            }
            if ((unsigned char)m_cUnknown226 < 18) {
                if (g_kPeriodicTimers.Advance(g_kPeriodicTimers.m_kOneSecond)) m_cUnknown226++;
                if (GetMovementBit(MOVEMENT_BIT_SWIMMING)) DriftWhileSwimming();
                if (GetMovementBit(MOVEMENT_BIT_FLYING)) DriftWhileFlying();
                m_fSteerAwayTime = 0.5f;
                MoveForward(this);
                return false;
            }
        }
    }

    // The remaining options are a visible path point or a stop.
    bool bUseGrid = true;
    m_cUnknown226 = 0;
    if (GetMovementBit(MOVEMENT_BIT_SWIMMING) || GetMovementBit(MOVEMENT_BIT_FLYING)) bUseGrid = false;
    Vector3 kNewPosition;
    kNewPosition.y = NiPoint3::ZERO.y;
    kNewPosition.z = NiPoint3::ZERO.z;
    kNewPosition.x = FLT_MAX;
    if (bUseGrid) {
        bool bMoving = false;
        if (HasMovingPackage(this)) bMoving = true;
        if (m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_FLEE && !bMoving) {
            kNewPosition = FindClosestPathPointInCell(this, GetReferencePosition());
            if (!SeePoint(this, &AsPoint(kNewPosition), GetHeight(), GetHeight()))
                kNewPosition.x = FLT_MAX;
        } else if (IsPathPoint(this, pPoint) && SeePoint(this, pPoint, GetHeight(), GetHeight())) {
            // Keep the plain return value alive for the copy into the fallback.
            const WalkPosition& kTarget = GetWalkPosition(*pPoint);
            memcpy(&kNewPosition, &kTarget, sizeof(kTarget));
        }
        if (kNewPosition.x != FLT_MAX) goto relocate;
    }
    StopMoving();
    if (!GetMovementBit(MOVEMENT_BIT_FLYING) && !GetActorBit(9)) SetInstantVelocity(NiPoint3::ZERO);
    m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
    goto finished;
relocate:
    SetPosition(&kNewPosition.x);
finished:
    return true;
}
