// CollisionResolver: an actor that runs into the land.
#include <game/ai_behavior.h>
#include <game/collision_vector.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// Of the part of a step up to the collision, what is really taken.
#define STEP_FACTOR 0.99f

extern const NiPoint3 g_kVfxUpAxis;   // 0x007de6c0

static inline const NiPoint3& GetNodeVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? *(const NiPoint3*)pNode->m_pkVelocities : NiPoint3::ZERO;
}

// IsWalkableSlope, with its three calls left out of line.
static inline bool IsWalkable(const CollisionVector& kNormal) {
    CollisionVector kUnit(kNormal);
    if (kUnit.Normalize() == 0.0f) return true;
    float fDot = kUnit * g_kVfxUpAxis;
    float fMaxClimbable = g_pWorldController->m_pMobManager->m_fDotProductOfMaxClimbableSlope;
    return fDot > fMaxClimbable;
}

// All three go up to the land and are put back on it; the return value says that the
// slope is too steep to walk on. Such a hit is kept in m_kCollision1D4, unless what
// is there is from an object.
bool CollisionResolver::TerrainSwimming(MobileObject* pMobile, Collision* pCollision) {   // 0x0054f560
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
    CollisionVector kStep;
    kStep.SetScaled(kVelocity, pMobile->m_fCollisionDeltaTime);
    CollisionVector kTaken;
    kTaken.SetScaled(kVelocity, pCollision->m_fTime);
    CollisionVector kLeft(kStep.x - kTaken.x, kStep.y - kTaken.y, kStep.z - kTaken.z);
    const NiPoint3& kPoint = pCollision->m_kPoint;
    CollisionVector kEnd(kPoint.x + kLeft.x, kPoint.y + kLeft.y, kPoint.z + kLeft.z);
    CollisionVector kNormal;
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    NiPoint3 kOnGround(0.0f, 0.0f, 0.0f);
    if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kOnGround)) {
        if (bTooSteep) pMobile->m_sUnknown24++;
        SetDifference(kLeft, kOnGround, kPoint);
        float fLength = kTaken.Unitize();
        CopyPoint(&kTaken, &(kTaken * (fLength * STEP_FACTOR)));
        CollisionVector kPush(NiPoint3::ZERO);
        CopyPoint(&kVelocity, &((kTaken + kLeft + kPush) / pMobile->m_fCollisionDeltaTime));
        pNode->SetVelocity(kVelocity);
        if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
        return bTooSteep;
    }
    return false;
}

// NOT MATCHING YET (0x0054f140): right size, 18 bytes. What is left is the order of
// two pairs of instructions: the store of the plane's distance in IntersectPlane
// and the push after it, and bTooSteep = false and a pop. About 100 variants tried.
bool CollisionResolver::TerrainFalling(MobileObject* pMobile, Collision* pCollision) {   // 0x0054f140
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
    float fFallSpeed = kVelocity.z;
    if (kVelocity.z > 0.0f) return false;
    CollisionVector kStep;
    kStep.SetScaled(kVelocity, pMobile->m_fCollisionDeltaTime);
    CollisionVector kTaken;
    kTaken.SetScaled(kVelocity, pCollision->m_fTime);
    CollisionVector kLeft(kStep.x - kTaken.x, kStep.y - kTaken.y, kStep.z - kTaken.z);
    const NiPoint3& kPoint = pCollision->m_kPoint;
    CollisionVector kEnd(kPoint.x + kLeft.x, kPoint.y + kLeft.y, kPoint.z + kLeft.z);
    CollisionVector kNormal;
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    NiPoint3 kOnGround(0.0f, 0.0f, 0.0f);
    if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kOnGround)) {
        if (bTooSteep) pMobile->m_sUnknown24++;
        SetDifference(kLeft, kOnGround, kPoint);
        float fLength = kTaken.Unitize();
        CopyPoint(&kTaken, &(kTaken * (fLength * STEP_FACTOR)));
        CopyPoint(&kVelocity, &((kTaken + kLeft) / pMobile->m_fCollisionDeltaTime));
        if (kVelocity.z > 0.0f) kVelocity.z = fFallSpeed;
        if (kVelocity.z < 0.0f && !bTooSteep) kVelocity.z = 0.0f;
        if (((MobileActor*)pMobile)->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FALLING && !bTooSteep) {
            kVelocity.x = 0.0f;
            kVelocity.y = 0.0f;
        }
        pNode->SetVelocity(kVelocity);
        if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
    } else {
        bTooSteep = false;
    }
    return bTooSteep;
}

// NOT MATCHING YET (0x0054ec30): 1271 bytes for 1261. With the point put back made
// in a scope of its own, the end point made by an inline function and Unitize written
// with *=, 49 bytes are left: which scratch register the last two flag tests use.
bool CollisionResolver::TerrainGround(MobileObject* pMobile, Collision* pCollision) {   // 0x0054ec30
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
    float fRise = kVelocity.z;
    CollisionVector kStep;
    kStep.SetScaled(kVelocity, pMobile->m_fCollisionDeltaTime);
    CollisionVector kTaken;
    kTaken.SetScaled(kVelocity, pCollision->m_fTime);
    CollisionVector kLeft(kStep.x - kTaken.x, kStep.y - kTaken.y, kStep.z - kTaken.z);
    float fLength = (float)kLeft.GetLength();
    const NiPoint3& kPoint = pCollision->m_kPoint;
    CollisionVector kEnd(kPoint.x + kLeft.x, kPoint.y + kLeft.y, kPoint.z + kLeft.z);
    CollisionVector kNormal;
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    if (!bTooSteep && !pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) return bTooSteep;
    if (!pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) {
        CollisionVector kSlanted;
        kSlanted = kNormal;
        kNormal.z = 0.0f;
        if (IsNearZero(kNormal.Unitize())) kNormal = kSlanted;
        pMobile->m_sUnknown24++;
    }
    NiPoint3 kOnGround(0.0f, 0.0f, 0.0f);
    if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kOnGround)) {
        CopyPoint(&kLeft, &CollisionVector(kOnGround.x - kPoint.x, kOnGround.y - kPoint.y, kOnGround.z - kPoint.z));
        if (!bTooSteep) {
            kLeft.Normalize();
            CopyPoint(&kLeft, &(kLeft * fLength));
        }
        fLength = kTaken.Normalize() * STEP_FACTOR;
        CopyPoint(&kTaken, &(kTaken * fLength));
        CollisionVector kPush(NiPoint3::ZERO);
        CopyPoint(&kVelocity, &((kTaken + kLeft + kPush) / pMobile->m_fCollisionDeltaTime));
        if (kVelocity.z > 0.0f && pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) kVelocity.z = fRise;
        pNode->SetVelocity(kVelocity);
        if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
        return bTooSteep;
    }
    if (bTooSteep && !pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) pMobile->m_sUnknown24--;
    return false;
}
