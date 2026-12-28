// CollisionResolver: an actor running into an object.
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/attack_state.h>
#include <game/collision_step.h>
#include <game/creature.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/vector3.h>

bool CollisionResolver::ActorHitObjectFalling(MobileObject* pMobile, Collision* pCollision) {
    bool bResult = ObjectFalling(pMobile, pCollision, false);
    PropTransferVelocity(pMobile, pCollision);
    return bResult;
}

bool CollisionResolver::ActorHitObject2000(MobileObject* pMobile, Collision* pCollision) {
    bool bResult = Object2000(pMobile, pCollision, false);
    PropTransferVelocity(pMobile, pCollision);
    return bResult;
}

inline void ActionData::SetAnimStateAttack(unsigned char ucState) { m_ucAnimStateAttack = ucState; }

static inline bool HasFlag(unsigned int uiFlags, int iBit) { return (uiFlags >> iBit) & 1; }

static inline bool IsDoorOpening(Reference* pDoor) {
    return pDoor->TestActionFlag(ACTION_FLAG_DOOR_JAMMED_OPENING) || pDoor->TestActionFlag(ACTION_FLAG_DOOR_OPENING);
}

// People, and the creatures that walk on two legs or can hold a weapon.
static inline bool CanUseHands(MobileActor* pActor) {
    return pActor->m_cActorType == ACTOR_TYPE_NPC || pActor->IsBipedCreature()
        || (pActor->m_cActorType == ACTOR_TYPE_CREATURE
            && HasFlag(((CreatureInstance*)((MobileCreature*)pActor)->m_pCreatureInstance)->m_pCreature->m_uiActorFlags, 2));   // CREATURE_FLAG_WEAPON_AND_SHIELD
}

// Whether the door has no lock or the actor has the key. Bug in the original: one
// that has a lock but is not locked counts as one that the actor can't open.
static inline bool CanUnlock(MobileActor* pActor, Reference* pDoor) {
    LockData* pLock = (LockData*)pDoor->GetAttachedLockData();
    return !pLock || ((pLock->m_iLocked & 1) && pLock->m_pKey && pActor->GetActorBase()->m_kInventory.Contains(pLock->m_pKey));
}

static inline bool LeadsSomewhere(AIPackage* pPackage) {
    return pPackage && !pPackage->m_bDone && (pPackage->m_cUnknown04 || pPackage->m_iPackageType == AI_PACKAGE_FOLLOW)
        && pPackage->m_iPackageType != AI_PACKAGE_WANDER;
}

// Fighting, fleeing, on the way back from a fight, or on a package with a goal.
static inline bool GoesThroughDoors(MobileActor* pActor) {
    return pActor->GetActorBit(MOBILE_BIT_IN_COMBAT) || pActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_PURSUE
        || pActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_FLEE || LeadsSomewhere(pActor->m_pAIPlanner->GetActivePackage())
        || pActor->m_cReturnStage;
}

// Doors get in the way: an actor that has somewhere to go opens the door, stepping
// back from one that opens towards it. The others walk out of the way of one that
// is opening.
bool CollisionResolver::ActorHitObjectGround(MobileObject* pMobile, Collision* pCollision) {   // 0x00550df0
    MobileActor* pActor = (MobileActor*)pMobile;
    bool bResult = ObjectGround(pMobile, pCollision, false);
    if (bResult) {
        if (!pMobile->GetActorBit(MOBILE_BIT_OBJECT_COLLISION_KEPT)) StoreCollision(pActor->m_kCollision1D4, *pCollision);
        Reference* pDoor = pCollision->m_pColliderRef;
        PhysicalObject* pBase = pDoor->m_pBaseObject;
        if (pBase->m_kObjectType.Get() == OBJECT_TYPE_DOOR && !pDoor->GetAttachedTravelDestination()) {
            if (CanUseHands(pActor) && CanUnlock(pActor, pDoor) && GoesThroughDoors(pActor) && !IsDoorOpening(pDoor)) {
                bool bBehind = IsInFrontOfDoor(pDoor, *pActor->GetPosition(), 0);
                if (bBehind) pActor->m_usMovementFlags = MOVEMENT_BACK | MOVEMENT_WALKING;
                if (!IsDoorOpening(pDoor)) {
                    pDoor->Activate(pActor->m_pReference, true);
                    pActor->m_sBlockingCollisions--;
                    pActor->m_kCollision1D4.m_bValid = false;
                    return false;
                }
                if (!pActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
                    pActor->m_sBlockingCollisions--;
                    pActor->m_kCollision1D4.m_bValid = false;
                }
            } else if (pActor->m_cActorType != ACTOR_TYPE_PLAYER && IsDoorOpening(pDoor)) {
                NiPoint3 kAway(NiPoint3::ZERO);
                bool bInWay = IsInFrontOfDoor(pDoor, *pActor->GetPosition(), &kAway);
                if (bInWay) {
                    ActorAnimationController* pController = pActor->GetAnimationController();
                    pController->StopTurning();
                    pActor->m_kActionData.SetAnimStateAttack(ATTACK_STATE_IDLE);
                    const NiPoint3& kHere = pActor->m_pReference->m_kPosition;
                    NiPoint3 kTarget(kHere.x + kAway.x, kHere.y + kAway.y, kHere.z + kAway.z);
                    pController->FacePoint(&kTarget, false);
                    pActor->m_fSteerAwayTime = 0.5f;
                    if (pActor->m_usMovementFlags != (MOVEMENT_FORWARD | MOVEMENT_RUNNING)) {
                        pActor->m_usMovementFlags = 0;
                        pActor->GetAnimationController()->StopTurning();
                        pActor->m_kActionData.SetAnimStateAttack(ATTACK_STATE_IDLE);
                        pActor->m_usMovementFlags |= MOVEMENT_FORWARD | MOVEMENT_RUNNING;
                    }
                    pActor->m_sBlockingCollisions--;
                    pActor->m_kCollision1D4.m_bValid = false;
                }
            }
        }
    }
    PropTransferVelocity(pMobile, pCollision);
    return bResult;
}
