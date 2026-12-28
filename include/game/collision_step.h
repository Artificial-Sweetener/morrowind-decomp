// What the collision resolver's functions for a mobile that runs into something
// share: each splits the step at the collision and changes what is left of it.
#ifndef GAME_COLLISION_STEP_H
#define GAME_COLLISION_STEP_H

#include <game/collision_vector.h>
#include <game/mob_manager.h>
#include <game/pointer_assign.h>
#include <game/world_controller.h>
#include <ni/NiAVObject.h>

// Of the part of a step up to the collision, what is really taken.
#define STEP_FACTOR 0.99f

extern const NiPoint3 g_kVfxUpAxis;   // 0x007de6c0

static inline const NiPoint3& GetNodeVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? *(const NiPoint3*)pNode->m_pkVelocities : NiPoint3::ZERO;
}

// IsWalkableSlope, with its three calls left out of line.
static inline bool IsWalkable(const NiPoint3& kNormal) {
    CollisionVector kUnit(kNormal);
    if (kUnit.Normalize() == 0.0f) return true;
    float fDot = kUnit * g_kVfxUpAxis;
    float fMaxClimbable = g_pWorldController->m_pMobManager->m_fDotProductOfMaxClimbableSlope;
    return fDot > fMaxClimbable;
}

// Collision::operator= with the copies of its members out of line.
static inline void StoreCollision(Collision& kTo, const Collision& kFrom) {
    kTo.m_bValid = kFrom.m_bValid;
    kTo.m_fTime = kFrom.m_fTime;
    CopyPoint(&kTo.m_kPoint, &kFrom.m_kPoint);
    CopyPoint(&kTo.m_kObjectPosition, &kFrom.m_kObjectPosition);
    CopyPoint(&kTo.m_kVelocity, &kFrom.m_kVelocity);
    (ObjectPointer&)kTo.m_spColliderRoot = (const ObjectPointer&)kFrom.m_spColliderRoot;
    kTo.m_pColliderRef = kFrom.m_pColliderRef;
    (ObjectPointer&)kTo.m_spNode34 = (const ObjectPointer&)kFrom.m_spNode34;
    kTo.m_kNormal = kFrom.m_kNormal;
    kTo.m_ucCollisionType = kFrom.m_ucCollisionType;
    kTo.m_ucProcessingState = kFrom.m_ucProcessingState;
}

#endif // GAME_COLLISION_STEP_H
