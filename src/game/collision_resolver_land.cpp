// CollisionResolver: an actor that runs into the land.
#include <game/ai_behavior.h>
#include <game/collision_step.h>
#include <game/collision_vector.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

static inline void SetSum(CollisionVector& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    kResult.Set(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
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
        if (bTooSteep) pMobile->m_sBlockingCollisions++;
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
        if (bTooSteep) pMobile->m_sBlockingCollisions++;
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

// NOT MATCHING YET (0x0054ec30): right size, 49 bytes. Only which scratch register
// the last two flag tests use, and that the first early return goes to the end that
// returns false. Loops, gotos and one condition around the rest give the same.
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
    CollisionVector kEnd;
    SetSum(kEnd, kPoint, kLeft);
    CollisionVector kNormal;
    {
        NiPoint3 kUnpacked;
        pCollision->m_kNormal.Unpack(kUnpacked);
        CopyPoint(&kNormal, &kUnpacked);
    }
    bool bTooSteep = !IsWalkable(kNormal);
    if (!bTooSteep && !pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) return bTooSteep;
    if (!pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) {
        CollisionVector kSlanted;
        kSlanted = kNormal;
        kNormal.z = 0.0f;
        if (IsNearZero(kNormal.UnitizeInPlace())) kNormal = kSlanted;
        pMobile->m_sBlockingCollisions++;
    }
    NiPoint3 kOnGround(0.0f, 0.0f, 0.0f);
    if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kOnGround)) {
        {
            CollisionVector kDifference(kOnGround.x - kPoint.x, kOnGround.y - kPoint.y, kOnGround.z - kPoint.z);
            CopyPoint(&kLeft, &kDifference);
        }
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
    if (bTooSteep && !pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) pMobile->m_sBlockingCollisions--;
    return false;
}
