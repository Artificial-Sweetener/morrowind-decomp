// CollisionResolver: an actor that runs into an object.
#include <game/ai_behavior.h>
#include <game/collision_vector.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/pointer_assign.h>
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

static inline void SetSum(CollisionVector& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    kResult.Set(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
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
        if (bTooSteep) pMobile->m_sUnknown24++;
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
