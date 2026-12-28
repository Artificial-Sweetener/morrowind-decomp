// CollisionResolver: an actor that runs into an object.
#include <game/ai_behavior.h>
#include <game/collision_step.h>
#include <game/collision_vector.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

static inline void SetSum(CollisionVector& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    kResult.Set(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
}

// Scales a point in place.
static inline void ScalePoint(NiPoint3& kPoint, float f) {
    float fX = kPoint.x, fY = kPoint.y, fZ = kPoint.z;
    CollisionVector kScaled(fX * f, fY * f, fZ * f);
    CopyPoint(&kPoint, &kScaled);
}

static inline bool IsDoor(BaseObject* pBase) { return pBase && pBase->m_kObjectType.Get() == OBJECT_TYPE_DOOR; }

// One that flies. With bStore set the collision is only kept, and only for the player.
// NOT MATCHING YET (0x005504c0): right size, 2 bytes: the last two jumps go to the
// second of two equal ends of the function, in the original to the first.
bool CollisionResolver::Object2000(MobileObject* pMobile, Collision* pCollision, bool bStore) {   // 0x005504c0
    if (pCollision->m_pColliderRef && bStore) {
        MobileActor* pActor = (MobileActor*)pMobile;
        if (pActor->m_cActorType == ACTOR_TYPE_PLAYER) {
            pActor->SetActorFlags(MOBILE_FLAG_OBJECT_COLLISION_KEPT, true);
            StoreCollision(pActor->m_kCollision1D4, *pCollision);
        }
        return false;
    }
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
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
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    NiPoint3 kInFront(0.0f, 0.0f, 0.0f);
    if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kInFront)) {
        if (bTooSteep) pMobile->m_sBlockingCollisions++;
        {
            CollisionVector kDifference(kInFront.x - kPoint.x, kInFront.y - kPoint.y, kInFront.z - kPoint.z);
            CopyPoint(&kLeft, &kDifference);
        }
        if (!bTooSteep) {
            kLeft.Normalize();
            CopyPoint(&kLeft, &(kLeft * fLength));
        }
        fLength = kTaken.Normalize() * STEP_FACTOR;
        CopyPoint(&kTaken, &(kTaken * fLength));
        CollisionVector kPush(NiPoint3::ZERO);
        if (pCollision->m_fTime == 0.0f && !(kPush == NiPoint3::ZERO)) {
            CopyPoint(&kVelocity, &(kPush / pMobile->m_fCollisionDeltaTime));
        } else {
            CopyPoint(&kVelocity, &((kTaken + kLeft + kPush) / pMobile->m_fCollisionDeltaTime));
        }
        pNode->SetVelocity(kVelocity);
        if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
    } else {
        bTooSteep = false;
    }
    return bTooSteep;
}

// The next three keep the collision for everyone but the player. The one way out
// at the end of the do block is the original's: both ends of the function are the
// same, and its jumps go to the first.

// One that walks. What is too steep to walk on is met as an upright wall, or, when
// the first box hit it, as a slope away from the point where the mobile touched it.
bool CollisionResolver::ObjectGround(MobileObject* pMobile, Collision* pCollision, bool bStore) {   // 0x0054f940
    if (pCollision->m_pColliderRef && bStore) {
        MobileActor* pActor = (MobileActor*)pMobile;
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER) {
            pActor->SetActorFlags(MOBILE_FLAG_OBJECT_COLLISION_KEPT, true);
            StoreCollision(pActor->m_kCollision1D4, *pCollision);
        }
        return false;
    }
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
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    if (bTooSteep) {
        if (!pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) {
            if (!pCollision->m_ucProcessingState) {
                NiPoint3 kTop;
                kTop = pCollision->m_kObjectPosition;
                kTop.z += pMobile->m_fHeight;
                CollisionVector kAway(kTop.x - kPoint.x, kTop.y - kPoint.y, kTop.z - kPoint.z);
                kNormal = kAway;
                kNormal.UnitizeInPlace();
                pMobile->m_uiActorFlags &= ~MOBILE_FLAG_ON_LAND;
                bTooSteep = false;
            } else {
                CollisionVector kSlanted;
                kSlanted = kNormal;
                kNormal.z = 0.0f;
                if (IsNearZero(kNormal.UnitizeInPlace())) kNormal = kSlanted;
                pMobile->m_sBlockingCollisions++;
            }
        } else {
            pMobile->m_sBlockingCollisions++;
        }
    }
    NiPoint3 kInFront(0.0f, 0.0f, 0.0f);
    do {
        if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kInFront)) {
            kLeft = (CollisionVector&)kInFront - kPoint;
            if (!bTooSteep) {
                kLeft.Normalize();
                CopyPoint(&kLeft, &(kLeft * fLength));
            }
            fLength = kTaken.Normalize() * STEP_FACTOR;
            CopyPoint(&kTaken, &(kTaken * fLength));
            CopyPoint(&kVelocity, &((kTaken + kLeft) / pMobile->m_fCollisionDeltaTime));
            if (kVelocity.z > 0.0f && pMobile->GetMovementBit(MOVEMENT_BIT_SLIDING)) kVelocity.z = fRise;
            pNode->SetVelocity(kVelocity);
            if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) {
                // An ordinary door stays kept, and so does anything a walking, running or sneaking mobile hits.
                if (!(IsDoor(pCollision->m_pColliderRef->m_pBaseObject) && !pCollision->m_pColliderRef->GetAttachedTravelDestination())
                    && pMobile->m_usMovementFlags <= (MOVEMENT_TURN_LEFT | MOVEMENT_TURN_RIGHT)) {
                    bTooSteep = false;
                    pMobile->m_sBlockingCollisions--;
                } else {
                    ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
                }
            }
            break;
        }
        if (bTooSteep && pCollision->m_ucProcessingState) pMobile->m_sBlockingCollisions--;
        bTooSteep = false;
    } while (false);
    return bTooSteep;
}

// One that falls. Something it lands on stops it; a corpse stays where it lands.
bool CollisionResolver::ObjectFalling(MobileObject* pMobile, Collision* pCollision, bool bStore) {   // 0x0054ffe0
    if (pCollision->m_pColliderRef && bStore) {
        MobileActor* pActor = (MobileActor*)pMobile;
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER) {
            pActor->SetActorFlags(MOBILE_FLAG_OBJECT_COLLISION_KEPT, true);
            StoreCollision(pActor->m_kCollision1D4, *pCollision);
        }
        return false;
    }
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
    if (kVelocity.z > 0.0f && !pCollision->m_ucProcessingState) return false;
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
    if (pCollision->m_ucProcessingState && !bTooSteep) return false;
    NiPoint3 kInFront(0.0f, 0.0f, 0.0f);
    do {
        if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kInFront)) {
            if (bTooSteep) pMobile->m_sBlockingCollisions++;
            SetDifference(kLeft, kInFront, kPoint);
            ScalePoint(kTaken, kTaken.Normalize() * STEP_FACTOR);
            CopyPoint(&kVelocity, &((kTaken + kLeft) / pMobile->m_fCollisionDeltaTime));
            if ((kVelocity.z < 0.0f && !bTooSteep && !pCollision->m_ucProcessingState) || (kVelocity.z > 0.0f && pCollision->m_kVelocity.z <= 0.0f)) {
                kVelocity.z = 0.0f;
            }
            if (((MobileActor*)pMobile)->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FALLING && !bTooSteep) {
                kVelocity.x = 0.0f;
                kVelocity.y = 0.0f;
            }
            pNode->SetVelocity(kVelocity);
            if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
            break;
        }
        bTooSteep = false;
    } while (false);
    return bTooSteep;
}

// One that swims.
bool CollisionResolver::ObjectSwimming(MobileObject* pMobile, Collision* pCollision, bool bStore) {   // 0x005509a0
    if (pCollision->m_pColliderRef && bStore) {
        MobileActor* pActor = (MobileActor*)pMobile;
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER) {
            pActor->SetActorFlags(MOBILE_FLAG_OBJECT_COLLISION_KEPT, true);
            StoreCollision(pActor->m_kCollision1D4, *pCollision);
        }
        return false;
    }
    NiNode* pNode = pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(pNode);
    CollisionVector kStep;
    kStep.SetScaled(kVelocity, pMobile->m_fCollisionDeltaTime);
    CollisionVector kTaken;
    kTaken.SetScaled(kVelocity, pCollision->m_fTime);
    CollisionVector kLeft(kStep.x - kTaken.x, kStep.y - kTaken.y, kStep.z - kTaken.z);
    const NiPoint3& kPoint = pCollision->m_kPoint;
    CollisionVector kEnd;
    SetSum(kEnd, kPoint, kLeft);
    CollisionVector kNormal;
    UnpackNormal(kNormal, pCollision->m_kNormal);
    bool bTooSteep = !IsWalkable(kNormal);
    NiPoint3 kInFront(0.0f, 0.0f, 0.0f);
    do {
        if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kInFront)) {
            if (bTooSteep) pMobile->m_sBlockingCollisions++;
            SetDifference(kLeft, kInFront, kPoint);
            float fLength = kTaken.Normalize() * STEP_FACTOR;
            CopyPoint(&kTaken, &(kTaken * fLength));
            CollisionVector kPush(NiPoint3::ZERO);
            CopyPoint(&kVelocity, &((kTaken + kLeft + kPush) / pMobile->m_fCollisionDeltaTime));
            pNode->SetVelocity(kVelocity);
            if (bTooSteep && !pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) ((MobileActor*)pMobile)->m_kCollision1D4 = *pCollision;
            break;
        }
        bTooSteep = false;
    } while (false);
    return bTooSteep;
}
