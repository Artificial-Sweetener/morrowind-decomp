// ActorAnimationController::ActionDataStateMachine.
#include <math.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/anim_group.h>
#include <game/attack_state.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/weapon.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

// Game settings only this function uses. The first one's name is the game's own.
enum { GMST_fStromWindSpeed = 0x3D1, GMST_fVoiceIdleOdds = 0x45C };

#define VOICE_IDLE_DISTANCE 3000.0f

// The actions of a weapon's group at which it comes into the hand and leaves it,
// and of an idle at which its loop starts.
enum { ACTION_EQUIP_ATTACH = 1, ACTION_UNEQUIP_DETACH = 4, ACTION_LOOP_START = 1 };

// The wind is normalised in double, a direction in float.
static inline void Unitize(WindVector& kVector) {
    double fY = kVector.y;
    double fZ = kVector.z;
    float fLength = (float)sqrt(kVector.x * kVector.x + (fY * fY + fZ * fZ));
    if (fLength > 0.000001f) {
        double fInverse = 1.0f / fLength;
        kVector.x *= fInverse;
        kVector.y *= fInverse;
        kVector.z *= fInverse;
    } else {
        kVector.x = 0.0f;
        kVector.y = 0.0f;
        kVector.z = 0.0f;
    }
}

struct Direction {
    float x;
    float y;
    float z;
};

static inline void Unitize(Direction& kVector) {
    float fLength = (float)sqrt(kVector.x * kVector.x + kVector.y * kVector.y + kVector.z * kVector.z);
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        kVector.x *= fInverse;
        kVector.y *= fInverse;
        kVector.z *= fInverse;
    } else {
        kVector.x = 0.0f;
        kVector.y = 0.0f;
        kVector.z = 0.0f;
    }
}

static inline Direction FlipX(const Direction& kDirection) {
    Direction kResult;
    kResult.x = -kDirection.x;
    kResult.y = kDirection.y;
    kResult.z = kDirection.z;
    return kResult;
}

static inline float GetTiming(AnimationData* pAnimation) { return pAnimation->m_afTiming[ANIM_PART_UPPER_BODY]; }

// Chooses what each part of the body plays next, from what the actor is doing:
// its block and attack, a stun, the way it moves, its idle, the wind and a
// torch. A part with nothing of its own to play follows another part.
void ActorAnimationController::ActionDataStateMachine() {   // 0x0053fba0
    m_fHeadwind = 0.0f;
    for (int i = 0; i < ANIM_PART_COUNT; i++) {
        switch ((unsigned char)m_pAnimationData->m_acCurrentAnimGroup[i]) {
        case ANIM_GROUP_JUMP:
        case ANIM_GROUP_JUMP_HAND_TO_HAND:
        case ANIM_GROUP_JUMP_ONE_HAND:
        case ANIM_GROUP_JUMP_TWO_CLOSE:
        case ANIM_GROUP_JUMP_TWO_WIDE:
            m_akNextAnimations[i].m_iStartFlag = ANIM_START_QUEUED;
            break;
        default:
            m_akNextAnimations[i].m_iStartFlag = ANIM_START_AT_ONCE;
            break;
        }
        m_akNextAnimations[i].m_ucGroup = m_ucAnimGroupIdle;
        m_akNextAnimations[i].m_fTiming = -1.0f;
        m_akNextAnimations[i].m_iLoopCount = -1;
    }
    if (m_ucAnimGroupMovement != ANIM_GROUP_NO_GROUP) {
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = m_ucAnimGroupMovement;
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
    }
    if (IsDyingOrDead(m_pMobileActor)) return;

    switch (m_pMobileActor->m_kActionData.m_ucBlockingState) {
    case 2:
        m_fRemainingBlockTime -= g_pWorldController->GetDeltaTime();
        if (m_fRemainingBlockTime < 0.0f) {
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_SHIELD;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = ANIM_START_AT_ONCE;
            m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking = ANIM_GROUP_SHIELD;
        }
        break;
    }

    switch (m_pMobileActor->m_kActionData.m_ucAnimStateAttack) {
    case ATTACK_STATE_READY:
        if ((unsigned char)m_pAnimationData->m_acCurrentAnimGroup[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction]
            == m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction) {
            m_akNextAnimations[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction].m_iStartFlag = ANIM_START_KEEP;
            m_akNextAnimations[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction].m_ucGroup
                = m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction;
        } else {
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
        }
        break;
    case ATTACK_STATE_WAIT:
        if (m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup >= ANIM_GROUP_IDLE_2
            && m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup <= ANIM_GROUP_IDLE_9) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iLoopCount = 0;
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
            m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_LOWER_BODY;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
        }
        break;
    case ATTACK_STATE_SWING_UP:
    case ATTACK_STATE_SWING_DOWN:
    case ATTACK_STATE_SWING_HIT:
    case ATTACK_STATE_SWING_FOLLOW_LIGHT:
    case ATTACK_STATE_SWING_FOLLOW_MEDIUM:
    case ATTACK_STATE_SWING_FOLLOW_HEAVY:
    case ATTACK_STATE_CASTING:
    case ATTACK_STATE_CASTING_FOLLOW:
        // A hit that is still playing goes on.
        if (m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction >= ANIM_GROUP_HIT_1
            && m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction <= ANIM_GROUP_SWIM_HIT_3
            && (unsigned char)m_pAnimationData->m_acCurrentAnimGroup[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction]
                == m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction) {
            m_akNextAnimations[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction].m_iStartFlag = ANIM_START_KEEP;
            m_akNextAnimations[m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction].m_ucGroup
                = m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction;
        }
        // The next arrow, bolt or thrown weapon appears in the hand.
        if (m_pMobileActor->m_kActionData.m_ucPhysicalAttackType == 4 && m_fAttachTiming != 0.0f
            && !m_pMobileActor->m_kActionData.m_pNockedProjectile
            && (unsigned char)m_pAnimationData->m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_ucAttackAnimGroup
            && g_pWorldController->GetDeltaTime() + m_pAnimationData->m_afTiming[ANIM_PART_UPPER_BODY] >= m_fAttachTiming) {
            if (m_pMobileActor->m_sReadiedAmmoCount) {
                if (m_pMobileActor->m_pReadiedAmmo == m_pMobileActor->m_pReadiedWeapon) {
                    m_pMobileActor->OnWeaponEquip();
                } else {
                    m_pMobileActor->LoadReadiedAmmo();
                }
            }
            m_fAttachTiming = 0.0f;
        }
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_ucAttackAnimGroup;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = m_fAttackFollowTiming;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = m_iPlaybackType;
        break;
    case ATTACK_STATE_READYING_WEAPON:
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_pMobileActor->GetReadiedWeaponAnimationGroup();
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_EQUIP;
        if (m_pMobileActor->GetReadiedWeaponAnimationGroup() == ANIM_GROUP_HAND_TO_HAND
            || ((unsigned char)m_pAnimationData->m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup
                && GetTiming(m_pAnimationData) >= m_pAnimationData->GetActionTiming(m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup, ACTION_EQUIP_ATTACH))) {
            m_pMobileActor->OnWeaponEquip();
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
            m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_UPPER_BODY;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
        }
        break;
    case ATTACK_STATE_UNREADYING_WEAPON:
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_pMobileActor->GetReadiedWeaponAnimationGroup();
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_UNEQUIP;
        if ((unsigned char)m_pAnimationData->m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup
            && GetTiming(m_pAnimationData) >= m_pAnimationData->GetActionTiming(m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup, ACTION_UNEQUIP_DETACH)) {
            m_pMobileActor->UnreadyWeapon();
            if (m_pMobileActor->m_cActorType != ACTOR_TYPE_PLAYER) m_pMobileActor->SetReadiedWeapon(0);
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
            m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_UPPER_BODY;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
        }
        break;
    case ATTACK_STATE_READYING_MAGIC:
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_SPELL_CAST;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_EQUIP;
        m_pMobileActor->m_uiActorFlags |= MOBILE_FLAG_SPELL_READIED;
        m_pMobileActor->UpdateOffhand();
        m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
        m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_UPPER_BODY;
        m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
        break;
    case ATTACK_STATE_UNREADYING_MAGIC:
        if (!m_pAnimationData->HasAnimGroupLayer(ANIM_GROUP_SPELL_CAST)) {
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
            m_pMobileActor->m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
            m_pMobileActor->UpdateOffhand();
        } else {
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_SPELL_CAST;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_UNEQUIP;
            m_pMobileActor->m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
            m_pMobileActor->UpdateOffhand();
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
            m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_UPPER_BODY;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
        }
        break;
    case ATTACK_STATE_KNOCKED_DOWN:
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_DOWN;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_DOWN;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_DOWN;
        } else {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_KNOCK_DOWN;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_KNOCK_DOWN;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_KNOCK_DOWN;
        }
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = -1.0f;
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = -1.0f;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = -1.0f;
        m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
        m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_LOWER_BODY;
        m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
        m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
        if (m_pMobileActor->m_kActionData.m_pNockedProjectile
            && m_pMobileActor->m_kActionData.m_pNockedProjectile->m_pFiringWeapon->m_cWeaponType == WEAPON_TYPE_BOW) {
            delete m_pMobileActor->m_kActionData.m_pNockedProjectile;
            m_pMobileActor->m_kActionData.m_pNockedProjectile = 0;
        }
        break;
    case ATTACK_STATE_KNOCKED_OUT:
        if (!m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)
            && m_pMobileActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_KNOCK_OUT;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_KNOCK_OUT;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_KNOCK_OUT;
        } else {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_OUT;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_OUT;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_SWIM_KNOCK_OUT;
        }
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = -1.0f;
        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = -1.0f;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = -1.0f;
        m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
        if (m_pMobileActor->m_kActionData.m_pNockedProjectile
            && m_pMobileActor->m_kActionData.m_pNockedProjectile->m_pFiringWeapon->m_cWeaponType == WEAPON_TYPE_BOW) {
            delete m_pMobileActor->m_kActionData.m_pNockedProjectile;
            m_pMobileActor->m_kActionData.m_pNockedProjectile = 0;
        }
        // Gets up again.
        if (m_pMobileActor->m_kFatigue.GetCurrent() > 0.0f) {
            m_pAnimationData->m_aiLoopCounts[ANIM_PART_LOWER_BODY] = 1;
            m_pAnimationData->m_aiLoopCounts[ANIM_PART_UPPER_BODY] = 1;
            m_pAnimationData->m_aiLoopCounts[ANIM_PART_LEFT_ARM] = 1;
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
            m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_LOWER_BODY;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
        }
        break;
    case ATTACK_STATE_PICKING_PROBING:
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_PICK_PROBE;
        m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
        m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_UPPER_BODY;
        m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
        break;
    }

    // Legs with nothing to do go along with the arms.
    if (m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup == m_ucAnimGroupIdle
        && !m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SNEAKING)
        && (!m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING) || m_ucAnimGroupIdle != ANIM_GROUP_IDLE_SWIM
            || m_pAnimationData->HasAnimGroupLayer(ANIM_GROUP_SWIM_ATTACK_1))
        && (!m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING) || !m_pAnimationData->HasAnimGroupLayer(ANIM_GROUP_SWIM_ATTACK_1)
            || (m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup >= ANIM_GROUP_SWIM_ATTACK_1
                && m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup <= ANIM_GROUP_SWIM_ATTACK_3))
        && (!m_pMobileActor->m_pReference->GetAttachedBodyPartManager() || m_ucAnimGroupIdle != ANIM_GROUP_IDLE_SPELL
            || m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup == ANIM_GROUP_SPELL_CAST)) {
        if (m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != m_ucAnimGroupIdle
            && m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != ANIM_GROUP_IDLE_STORM) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag;
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup;
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming;
        } else if (m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup != ANIM_GROUP_IDLE_STORM) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag;
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming;
        }
    }

    // A stun: a light one is a random hit, played by the legs alone.
    if (m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect != ANIM_GROUP_NO_GROUP) {
        if (m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != ANIM_GROUP_KNOCK_OUT
            && m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != ANIM_GROUP_KNOCK_DOWN
            && m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != ANIM_GROUP_SWIM_KNOCK_OUT
            && m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != ANIM_GROUP_SWIM_KNOCK_DOWN) {
            if (m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect == ANIM_GROUP_KNOCK_DOWN) {
                if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_SWIM_HIT_1 + TES3_Rand(0) % 3;
                    if (!m_pAnimationData->HasAnimGroupLayer(m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup)) {
                        m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_HIT_1 + TES3_Rand(0) % 5;
                    }
                } else {
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_HIT_1 + TES3_Rand(0) % 5;
                }
                if (!m_pAnimationData->HasAnimGroupLayer(m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup)) {
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_HIT_1;
                    if (!m_pAnimationData->HasAnimGroupLayer(ANIM_GROUP_HIT_1)) {
                        m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
                    }
                }
                if (m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect != ANIM_GROUP_NO_GROUP) {
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = -1.0f;
                    if (!m_pMobileActor->IsAttackingOrCasting()) {
                        m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
                    }
                    m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_LOWER_BODY;
                    m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
                    m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
                }
            } else {
                m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect;
                if (!m_pAnimationData->HasAnimGroupLayer(m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup)) {
                    m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup = ANIM_GROUP_HIT_1;
                }
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
                m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
                m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming = -1.0f;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = -1.0f;
                m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = -1.0f;
                m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
                m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = ANIM_START_AT_ONCE;
                m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READY;
                m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction = ANIM_PART_LOWER_BODY;
                m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
                m_pMobileActor->m_kActionData.m_ucBlockingState = 0;
                m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
                m_pMobileActor->m_kActionData.m_ucPhysicalAttackType = 0;
                m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking = ANIM_GROUP_NO_GROUP;
                m_pMobileActor->m_kActionData.m_fAttackSwing = 0.0f;
                m_pMobileActor->m_kActionData.m_fSwingTimer = 0.0f;
                m_pMobileActor->m_kActionData.m_fPhysicalDamage = 0.0f;
                m_pMobileActor->m_kActionData.SetHitTarget(0, 0);
            }
        } else {
            m_pMobileActor->m_kActionData.m_ucAnimGroupStunEffect = ANIM_GROUP_NO_GROUP;
        }
    }

    // The idles with a weapon or spell in hand loop a few times.
    switch (m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup) {
    case ANIM_GROUP_IDLE_HAND_TO_HAND:
    case ANIM_GROUP_IDLE_ONE_HAND:
    case ANIM_GROUP_IDLE_TWO_CLOSE:
    case ANIM_GROUP_IDLE_TWO_WIDE:
    case ANIM_GROUP_IDLE_SPELL:
    case ANIM_GROUP_IDLE_CROSSBOW:
        if (m_pAnimationData->GetActionTiming(m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup, ANIM_ACTION_LOOP_STOP)
            != m_pAnimationData->GetActionTiming(m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup, ACTION_LOOP_START)) {
            m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iLoopCount = TES3_Rand(0) % 4 + 1;
        }
        break;
    }

    // Outdoors in a storm, an actor with empty hands who faces the wind shields
    // the eyes.
    WindVector kWind;
    g_pWorldController->m_pWeatherController->GetWindVelocity(kWind);
    float fWindSpeed = g_pWorldController->m_pWeatherController->GetBlendedWindSpeed();
    float fStormWindSpeed = g_pWorldController->GetFloatGameSetting(GMST_fStromWindSpeed);
    Unitize(kWind);
    bool bShieldEyes = false;
    if ((!g_pDataHandler->GetCurrentCell()->IsInterior() || g_pDataHandler->GetCurrentCell()->BehavesAsExterior())
        && !m_pMobileActor->IsUnderwater(64.0f) && fWindSpeed > fStormWindSpeed && !m_pMobileActor->GetFlagWerewolf()) {
        NiMatrix3 kOrientation = m_pMobileActor->GetOrientation();
        // Forwards is the rotation's second row with x turned round.
        const Direction& kRow = *(const Direction*)kOrientation.m_pEntry[1];
        Direction kFacing;
        kFacing.x = kRow.x;
        kFacing.y = kRow.y;
        kFacing.z = kRow.z;
        Unitize(kFacing);
        kFacing = FlipX(kFacing);
        m_fHeadwind = kWind.x * kFacing.x + kWind.y * kFacing.y + kWind.z * kFacing.z;
        if (m_fHeadwind < -0.5f && !m_pMobileActor->GetActorBit(MOBILE_BIT_WEAPON_DRAWN) && !m_pMobileActor->GetActorBit(MOBILE_BIT_SPELL_READIED)
            && m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup == m_ucAnimGroupIdle
            && m_ucAnimGroupIdle != ANIM_GROUP_IDLE_CROSSBOW && m_ucAnimGroupIdle != ANIM_GROUP_IDLE_SPELL) {
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = ANIM_GROUP_IDLE_STORM;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = -1.0f;
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iLoopCount = -1;
            bShieldEyes = true;
        }
    }
    if (!bShieldEyes) {
        if (m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup == m_ucAnimGroupIdle
            && m_ucAnimGroupIdle != ANIM_GROUP_IDLE_CROSSBOW && m_ucAnimGroupIdle != ANIM_GROUP_IDLE_SPELL) {
            if (m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup != m_ucAnimGroupIdle) {
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming;
            } else {
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
                m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming;
            }
        }
    }
    if (m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup == m_ucAnimGroupIdle) {
        if ((m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup != m_ucAnimGroupIdle
                || m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup == ANIM_GROUP_IDLE_CROSSBOW
                || m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup == ANIM_GROUP_IDLE_SPELL)
            && m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup != ANIM_GROUP_IDLE_STORM) {
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = m_akNextAnimations[ANIM_PART_UPPER_BODY].m_fTiming;
        } else {
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_iStartFlag;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup;
            m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = m_akNextAnimations[ANIM_PART_LOWER_BODY].m_fTiming;
        }
    }

    // The hand comes down at once indoors, and otherwise when it is done.
    if ((unsigned char)m_pAnimationData->m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == ANIM_GROUP_IDLE_STORM) {
        if (g_pDataHandler->m_pCurrentInteriorCell && !g_pDataHandler->m_pCurrentInteriorCell->BehavesAsExterior()) {
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_AT_ONCE;
        } else if (m_akNextAnimations[ANIM_PART_UPPER_BODY].m_ucGroup != ANIM_GROUP_IDLE_STORM
            && m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag == ANIM_START_AT_ONCE) {
            m_akNextAnimations[ANIM_PART_UPPER_BODY].m_iStartFlag = ANIM_START_QUEUED;
        }
    }

    // The torch is put away for spells and bare fists.
    if (m_pMobileActor->m_pTorchSlot && !m_pMobileActor->GetActorBit(MOBILE_BIT_SPELL_READIED)
        && (!m_pMobileActor->GetActorBit(MOBILE_BIT_WEAPON_DRAWN) || m_pMobileActor->m_pReadiedWeapon)) {
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_ucGroup = ANIM_GROUP_TORCH;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_iStartFlag = ANIM_START_AT_ONCE;
        m_akNextAnimations[ANIM_PART_LEFT_ARM].m_fTiming = -1.0f;
    }

    // Parts whose group the model does not have use one that it has.
    unsigned char ucFallback = ANIM_GROUP_IDLE;
    if (m_pAnimationData->HasAnimGroupLayer(m_ucAnimGroupIdle)) ucFallback = m_ucAnimGroupIdle;
    if (m_ucAnimGroupMovement != ANIM_GROUP_NO_GROUP && m_pAnimationData->HasAnimGroupLayer(m_ucAnimGroupMovement)) {
        ucFallback = m_ucAnimGroupMovement;
    }
    if (m_ucAttackAnimGroup != ANIM_GROUP_NO_GROUP && m_pAnimationData->HasAnimGroupLayer(m_ucAttackAnimGroup)) {
        ucFallback = m_ucAttackAnimGroup;
    }
    for (i = 0; i < ANIM_PART_COUNT; i++) {
        if (!m_pAnimationData->HasAnimGroupLayer(m_akNextAnimations[i].m_ucGroup)) {
            m_akNextAnimations[i].m_ucGroup = ucFallback;
            if (ucFallback == m_ucAnimGroupMovement || ucFallback == ANIM_GROUP_IDLE) {
                m_akNextAnimations[i].m_fTiming = -1.0f;
                m_akNextAnimations[i].m_iStartFlag = ANIM_START_AT_ONCE;
            } else if (ucFallback == m_ucAttackAnimGroup) {
                m_akNextAnimations[i].m_fTiming = m_fAttackFollowTiming;
                m_akNextAnimations[i].m_iStartFlag = m_iPlaybackType;
            }
        }
    }

    // Now and then an idle actor near the player says something.
    MobileActor* pActor = m_pMobileActor;
    if (pActor != (MobileActor*)g_pWorldController->GetMobilePlayer()) {
        if (pActor->m_pReference->m_spSceneNode && pActor->m_iHello && !pActor->m_pReference->m_spSceneNode->GetAppCulled()
            && m_akNextAnimations[ANIM_PART_LOWER_BODY].m_ucGroup <= ANIM_GROUP_IDLE_9) {
            float fDeltaTime = g_pWorldController->GetDeltaTime();
            float fRoll = (float)(TES3_Rand(0) % 10000);
            if (g_pWorldController->GetFloatGameSetting(GMST_fVoiceIdleOdds) * fDeltaTime > fRoll
                && m_pMobileActor->m_fSimulationDistance < VOICE_IDLE_DISTANCE
                && CanSee(((MobileActor*)g_pWorldController->GetMobilePlayer())->GetReferencePosition(),
                    ((MobileActor*)g_pWorldController->GetMobilePlayer())->GetHeight(),
                    m_pMobileActor->GetReferencePosition(), m_pMobileActor->GetHeight())) {
                m_pMobileActor->PlayVoiceover(1);
            }
        }
    }
}
