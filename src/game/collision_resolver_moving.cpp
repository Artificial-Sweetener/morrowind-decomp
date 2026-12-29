// CollisionResolver: a mobile that runs into another one.
#include <float.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/collision_step.h>
#include <game/collision_vector.h>
#include <game/debug.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// The cosine between the normal and the way there, when it is walked into head on.
#define HEAD_ON -0.7f

// A scene node with the getter that stays out of line.
class MovingNode : public NiNode {
public:
    const NiPoint3* GetVelocity();   // 0x0050e100: NiPoint3::ZERO when it has none
};

// One in the air: it goes up to the other mobile and is put back in front of it,
// and stops falling. Always returns false. The name is in the messages.
bool CollisionResolver::ResolveMovingFalling(MobileObject* pMobile, Collision* pCollision) {   // 0x00551710
    MovingNode* pNode = (MovingNode*)(NiNode*)pMobile->m_pReference->m_spSceneNode;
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
    if (!IsNearZero((float)kNormal.GetLength())) {
        NiPoint3 kInFront(0.0f, 0.0f, 0.0f);
        if (IntersectPlane(kEnd, kNormal, kPoint, kNormal, &kInFront)) {
            SetDifference(kLeft, kInFront, kPoint);
            float fLength = kTaken.Unitize();
            CopyPoint(&kTaken, &(kTaken * (fLength * STEP_FACTOR)));
            CopyPoint(&kVelocity, &((kTaken + kLeft) / pMobile->m_fCollisionDeltaTime));
            if (kVelocity.z < 0.0f) kVelocity.z = 0.0f;
            pNode->SetVelocity(kVelocity);
            if (_isnan(pNode->GetVelocity()->x)) {
                ReportWarning("CollisionResolver::ResolveMovingFalling qnan %s", ((MobileActor*)pMobile)->GetBaseObjectName());
            }
        } else {
            DebugTrace("CollisionResolver::ResolveMovingFalling: actor = %s IntersectRayPlane reports no intersection! Ignoring this collision record",
                       ((MobileActor*)pMobile)->GetBaseObjectName());
        }
    }
    return false;
}

static inline float GetZ(const NiPoint3& kPoint) { return kPoint.z; }

// One on the ground: it goes up to the other mobile and is put back in front of it.
// One that walks straight at the other's front is also turned aside a little. One
// that follows somebody and starts out in the other's box is pushed out of it, for
// a few times at most.
bool CollisionResolver::ActorGround(MobileObject* pMobile, Collision* pCollision) {   // 0x005511d0
    // Keep the node with its step and the pairs of vectors together for VC6's stack layout.
    struct Motion {
        MovingNode* pNode;
        CollisionVector kStep;
    } kMotion;
    kMotion.pNode = (MovingNode*)(NiNode*)pMobile->m_pReference->m_spSceneNode;
    NiPoint3 kVelocity;
    kVelocity = GetNodeVelocity(kMotion.pNode);
    kMotion.kStep.SetScaled(kVelocity, pMobile->m_fCollisionDeltaTime);
    CollisionVector kTaken;
    kTaken.SetScaled(kVelocity, pCollision->m_fTime);
    CollisionVector kLeft(kMotion.kStep.x - kTaken.x, kMotion.kStep.y - kTaken.y, kMotion.kStep.z - kTaken.z);
    const NiPoint3& kPoint = pCollision->m_kPoint;
    CollisionVector kEnd(kPoint.x + kLeft.x, kPoint.y + kLeft.y, kPoint.z + kLeft.z);
    CollisionVector kNormal;
    UnpackNormal(kNormal, pCollision->m_kNormal);

    struct Contact { CollisionVector kFacing, kHeading; } kContact;
    kContact.kFacing = kNormal;
    kContact.kHeading = pCollision->m_kVelocity;
    kContact.kFacing.Unitize();
    kContact.kHeading.Unitize();
    if (kContact.kFacing.Dot(kContact.kHeading) < HEAD_ON && ((MobileActor*)pMobile)->m_cActorType != ACTOR_TYPE_PLAYER) {
        // Half of the normal turned left. It is scaled in two steps, as in the original.
        CollisionVector kSide;
        const float& fZ = GetZ(NiPoint3::ZERO);
        kSide.x = kNormal.y * -0.5f;
        kSide.y = kNormal.x * 0.5f;
        kSide.Set(kSide.x * 0.5f, kSide.y * 0.5f, fZ * 0.5f);
        float fX = kSide.x;
        kNormal.x += fX;
        kNormal.y += kSide.GetY();
        kNormal.z += kSide.GetZ();
        kNormal.UnitizeInPlace();
    }

    struct Plane { CollisionVector kSlanted, kInFront; } kPlane;
    kPlane.kSlanted = kNormal;
    kNormal.z = 0.0f;
    if (IsNearZero(kNormal.Normalize())) CopyPoint(&kNormal, &kPlane.kSlanted);
    kPlane.kInFront.Set(0.0f, 0.0f, 0.0f);
    if (IntersectRayPlane(&kEnd, &kNormal, &kPoint, &kNormal, &kPlane.kInFront)) {
        CopyPoint(&kLeft, &(kPlane.kInFront - kPoint));
        float fLength = kTaken.Normalize() * STEP_FACTOR;
        CopyPoint(&kTaken, &(kTaken * fLength));
        CollisionVector kPush(NiPoint3::ZERO);
        if (pCollision->m_fTime < 0.001f && ((MobileActor*)pMobile)->m_cActorType != ACTOR_TYPE_PLAYER && ((MobileActor*)pMobile)->m_pAIPlanner->GetActivePackage() &&
            ((MobileActor*)pMobile)->m_pAIPlanner->GetActivePackage()->m_iPackageType == AI_PACKAGE_FOLLOW && g_pWorldController->m_ucForcedCollisions > 0) {
            GetPushApart(pMobile, pCollision, &kPush, true);
            g_pWorldController->m_ucForcedCollisions--;
        }

        struct Displacement { CollisionVector kTotal, kSum; } kMove;
        CopyPoint(&kVelocity, &(static_cast<CollisionVector&>(kTaken.Add(kMove.kSum, kLeft).Add(kMove.kTotal, kPush)) /
                                pMobile->m_fCollisionDeltaTime));
        const Motion& kResult = kMotion;
        MovingNode* pNode = kResult.pNode;
        pNode->SetVelocity(kVelocity);
        if (_isnan(pNode->GetVelocity()->x)) ReportWarning("Velocity qnan %s", ((MobileActor*)pMobile)->GetBaseObjectName());
    }
    return false;
}
