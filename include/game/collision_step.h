// What the collision resolver's functions for a mobile that runs into something
// share: each splits the step at the collision and changes what is left of it.
#ifndef GAME_COLLISION_STEP_H
#define GAME_COLLISION_STEP_H

#include <game/collision_vector.h>
#include <game/mob_manager.h>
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

#endif // GAME_COLLISION_STEP_H
