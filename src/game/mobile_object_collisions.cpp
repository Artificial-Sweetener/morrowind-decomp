// MobileObject: looking for what the next step runs into.
#include <game/collision_group.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/attack_state.h>
#include <game/mobile_active.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// An actor that stands still and does nothing can't run into anything.
// m_ucAnimGroupMovement is the animation group it plays.
static inline bool NeedsCollisions(MobileActor* pActor) {
    return pActor->GetAnimationController()->m_ucAnimGroupMovement > 0x11
        || (pActor->IsDyingOrDeadAnim() && pActor->GetActionData().m_ucAnimStateAttack != ATTACK_STATE_DEAD)
        || pActor->GetActionData().m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FLOATING_UP
        || pActor->IsAttackingOrCasting()
        || pActor->GetActionData().m_cAIBehaviorState == AI_BEHAVIOR_ATTACK
        || pActor->GetMovementBit(MOVEMENT_BIT_JUMPING) || pActor->GetMovementBit(MOVEMENT_BIT_FALLING)   // jumping, falling
        || pActor->GetActionData().m_ucAnimStateAttack == ATTACK_STATE_KNOCKED_DOWN
        || pActor->GetActionData().m_ucAnimStateAttack == ATTACK_STATE_KNOCKED_OUT
        || pActor->GetActionData().m_ucAnimStateAttack == ATTACK_STATE_DYING
        || g_pWorldController->m_ucForcedCollisions > 0;
}

// The last IsActor() has no effect, as in the original.
void MobileObject::GatherCollisions(float fDeltaTime) {   // 0x00560ee0
    m_fCollisionDeltaTime = fDeltaTime;
    m_sBlockingCollisions = 0;
    if (IsActive(this) && GetActorBit(MOBILE_BIT_COLLISION_ACTIVE) && g_pWorldController->m_bCollisionEnabled && m_pCollisionGroup) {
        if ((GetActorBit(3) && m_usMovementFlags > MOVEMENT_ANY_DIRECTION)
            || (IsActor() && NeedsCollisions((MobileActor*)this))) {
            m_pReference->m_spSceneNode->Update(0.0f, false, false);
            CollideWithTerrain(m_fCollisionDeltaTime);
            ((CollisionGroup*)m_pCollisionGroup)->FindCollisions(m_fCollisionDeltaTime);
        } else {
            IsActor();
        }
    }
}
