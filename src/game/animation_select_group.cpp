// ActorAnimationController::SelectActorAnimation: which group shows the way an
// actor moves. Not every model has every group.
#include <game/actor_animation_controller.h>
#include <game/attack_state.h>
#include <game/mobile.h>

// Groups that only this file asks for by number.
enum {
    ANIM_GROUP_SWIM_WALK_FORWARD = 0x2B,
    ANIM_GROUP_SWIM_WALK_BACK = 0x2C,
    ANIM_GROUP_SWIM_WALK_LEFT = 0x2D,
    ANIM_GROUP_SWIM_WALK_RIGHT = 0x2E,
    ANIM_GROUP_SWIM_RUN_FORWARD = 0x2F,
    ANIM_GROUP_SWIM_RUN_BACK = 0x30,
    ANIM_GROUP_SWIM_RUN_LEFT = 0x31,
    ANIM_GROUP_SWIM_RUN_RIGHT = 0x32,
    ANIM_GROUP_SWIM_TURN_LEFT = 0x33,
    ANIM_GROUP_SWIM_TURN_RIGHT = 0x34,
    ANIM_GROUP_WALK_FORWARD = 0x35,
    ANIM_GROUP_WALK_BACK = 0x36,
    ANIM_GROUP_WALK_LEFT = 0x37,
    ANIM_GROUP_WALK_RIGHT = 0x38,
    ANIM_GROUP_TURN_LEFT = 0x39,
    ANIM_GROUP_TURN_RIGHT = 0x3A,
    ANIM_GROUP_RUN_FORWARD = 0x3B,
    ANIM_GROUP_RUN_BACK = 0x3C,
    ANIM_GROUP_RUN_LEFT = 0x3D,
    ANIM_GROUP_RUN_RIGHT = 0x3E,
    ANIM_GROUP_SNEAK_FORWARD = 0x3F,
    ANIM_GROUP_SNEAK_BACK = 0x40,
    ANIM_GROUP_SNEAK_LEFT = 0x41,
    ANIM_GROUP_SNEAK_RIGHT = 0x42,
    ANIM_GROUP_JUMP = 0x43,
    ANIM_GROUP_SPELL_TURN_LEFT = 0x81,
    ANIM_GROUP_SPELL_TURN_RIGHT = 0x82
};
enum { MOVEMENT_TURNING = MOVEMENT_TURN_LEFT | MOVEMENT_TURN_RIGHT };

static inline bool IsDeathGroup(unsigned char ucGroup) {
    switch (ucGroup) {
    case ANIM_GROUP_DEATH_1:
    case ANIM_GROUP_DEATH_2:
    case ANIM_GROUP_DEATH_3:
    case ANIM_GROUP_DEATH_4:
    case ANIM_GROUP_DEATH_5:
    case ANIM_GROUP_DEATH_KNOCK_DOWN:
    case ANIM_GROUP_DEATH_KNOCK_OUT:
    case ANIM_GROUP_SWIM_DEATH:
    case ANIM_GROUP_SWIM_DEATH_2:
    case ANIM_GROUP_SWIM_DEATH_3:
    case ANIM_GROUP_SWIM_DEATH_KNOCK_DOWN:
    case ANIM_GROUP_SWIM_DEATH_KNOCK_OUT:
        return true;
    }
    return false;
}

// Takes a group if the model has it.
#define TRY_GROUP(iGroup) \
    if (m_pAnimationData->HasAnimGroupLayer(iGroup)) m_ucAnimGroupMovement = iGroup
// The same, first the one for the weapon in hand.
#define TRY_WEAPON_GROUP(iGroup) \
    if (m_pAnimationData->HasAnimGroupLayer(iWeapon + iGroup)) m_ucAnimGroupMovement = iWeapon + iGroup; \
    else TRY_GROUP(iGroup)

void ActorAnimationController::SelectActorAnimation() {   // 0x0053f2d0
    if (!m_bTurning) PlayIdle(ANIM_GROUP_IDLE, false);
    m_ucAnimGroupMovement = ANIM_GROUP_NO_GROUP;
    if (m_pMobileActor->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DYING) {
        if (IsDeathGroup(m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction)) m_ucAnimGroupMovement = m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction;
        else OnActorDeath();
        return;
    }
    // What to add to a group for the one of the weapon in hand.
    int iWeapon = m_pMobileActor->GetWeaponTypeOffset();
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FALLING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
        TRY_WEAPON_GROUP(ANIM_GROUP_JUMP);
    }
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
        TRY_WEAPON_GROUP(ANIM_GROUP_JUMP);
    }
    if (m_pMobileActor->Is3rdPerson() && m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)) {
            if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
                TRY_GROUP(ANIM_GROUP_SWIM_RUN_FORWARD);
            } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
                TRY_GROUP(ANIM_GROUP_SWIM_RUN_BACK);
            }
            if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
                TRY_GROUP(ANIM_GROUP_SWIM_RUN_LEFT);
            } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
                TRY_GROUP(ANIM_GROUP_SWIM_RUN_RIGHT);
            }
        } else {
            if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
                TRY_GROUP(ANIM_GROUP_SWIM_WALK_FORWARD);
            } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
                TRY_GROUP(ANIM_GROUP_SWIM_WALK_BACK);
            }
            if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
                TRY_GROUP(ANIM_GROUP_SWIM_WALK_LEFT);
            } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
                TRY_GROUP(ANIM_GROUP_SWIM_WALK_RIGHT);
            }
        }
    }
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SNEAKING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_SNEAK_FORWARD);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_SNEAK_BACK);
        }
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_SNEAK_LEFT);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_SNEAK_RIGHT);
        }
    }
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_RUN_FORWARD);
            else { TRY_WEAPON_GROUP(ANIM_GROUP_WALK_FORWARD); }
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_RUN_BACK);
            else { TRY_WEAPON_GROUP(ANIM_GROUP_WALK_BACK); }
        }
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_RUN_LEFT);
            else { TRY_WEAPON_GROUP(ANIM_GROUP_WALK_LEFT); }
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_RUN_RIGHT);
            else { TRY_WEAPON_GROUP(ANIM_GROUP_WALK_RIGHT); }
        }
    }
    if ((m_pMobileActor->GetMovementBit(MOVEMENT_BIT_WALKING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP)
        || (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP)
        || (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FLYING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP)) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_WALK_FORWARD);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_WALK_BACK);
        }
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_WALK_LEFT);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP) {
            TRY_WEAPON_GROUP(ANIM_GROUP_WALK_RIGHT);
        }
    }
    // Turning on the spot shows only from outside.
    if (m_pMobileActor->Is3rdPerson() && (m_pMobileActor->m_usMovementFlags & MOVEMENT_TURNING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP
        && m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_LEFT)) {
            TRY_GROUP(ANIM_GROUP_SWIM_TURN_LEFT);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_RIGHT)) {
            TRY_GROUP(ANIM_GROUP_SWIM_TURN_RIGHT);
        }
    }
    if (m_pMobileActor->Is3rdPerson() && (m_pMobileActor->m_usMovementFlags & MOVEMENT_TURNING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP
        && m_pMobileActor->GetActorBit(MOBILE_BIT_SPELL_READIED)) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_LEFT)) {
            TRY_GROUP(ANIM_GROUP_SPELL_TURN_LEFT);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_RIGHT)) {
            TRY_GROUP(ANIM_GROUP_SPELL_TURN_RIGHT);
        }
    }
    if (m_pMobileActor->Is3rdPerson() && (m_pMobileActor->m_usMovementFlags & MOVEMENT_TURNING) && m_ucAnimGroupMovement == ANIM_GROUP_NO_GROUP
        && !m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SNEAKING)) {
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_LEFT)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_TURN_LEFT);
        } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_TURN_RIGHT)) {
            TRY_WEAPON_GROUP(ANIM_GROUP_TURN_RIGHT);
        }
    }
}
