// ActorAnimationController::SelectMovementAnimationAndUpdate: starts the groups
// chosen for the parts of the body, plays them at the actor's pace, and ends
// the block, the hit or the death that has run out.
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/attack_state.h>
#include <game/game_setting_ids.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>

float GetPointDistance(const NiPoint3* pFirst, const NiPoint3* pSecond);   // 0x0053ad70
void UpdateInventoryCharacterImage(int iForce);                            // 0x005cd2a0

// Settings and groups that only this file asks for by number.
enum { GMST_fWereWolfRunMult = 0x4D5 };
enum {
    ANIM_GROUP_SWIM_WALK_FORWARD = 0x2B,
    ANIM_GROUP_SWIM_WALK_BACK = 0x2C,
    ANIM_GROUP_SWIM_WALK_LEFT = 0x2D,
    ANIM_GROUP_SWIM_WALK_RIGHT = 0x2E,
    ANIM_GROUP_SWIM_TURN_LEFT = 0x33,
    ANIM_GROUP_SWIM_TURN_RIGHT = 0x34,
    ANIM_GROUP_WALK_FORWARD = 0x35,
    ANIM_GROUP_WALK_BACK = 0x36,
    ANIM_GROUP_WALK_LEFT = 0x37,
    ANIM_GROUP_WALK_RIGHT = 0x38,
    ANIM_GROUP_TURN_LEFT = 0x39,
    ANIM_GROUP_TURN_RIGHT = 0x3A,
    ANIM_GROUP_TURN_LEFT_HAND_TO_HAND = 0x48,
    ANIM_GROUP_TURN_RIGHT_HAND_TO_HAND = 0x49,
    ANIM_GROUP_TURN_LEFT_ONE_HAND = 0x57,
    ANIM_GROUP_TURN_RIGHT_ONE_HAND = 0x58,
    ANIM_GROUP_TURN_LEFT_TWO_HAND = 0x66,
    ANIM_GROUP_TURN_RIGHT_TWO_HAND = 0x67,
    ANIM_GROUP_TURN_LEFT_TWO_WIDE = 0x75,
    ANIM_GROUP_TURN_RIGHT_TWO_WIDE = 0x76
};

// The first actions of a group that is not an attack.
enum { ANIM_ACTION_START = 0, ANIM_ACTION_STOP = 1 };

// AnimationData::m_uiFlags: the parts that were started or moved. Working names.
enum { ANIM_FLAG_LOWER_BODY = 1, ANIM_FLAG_UPPER_BODY = 2, ANIM_FLAG_LEFT_ARM = 4 };

#define MAX_RATE 10.0f               // of the playback
#define STANDING_SPEED 0.75f         // of the speed, neither ahead nor back
#define KEEP_STEP_DISTANCE 200.0f    // a follower this close plays at the leader's rate
#define OWN_STEP_DISTANCE 600.0f     // and this far at its own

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

static inline bool IsTurnGroup(unsigned char ucGroup) {
    switch (ucGroup) {
    case ANIM_GROUP_SWIM_TURN_LEFT:
    case ANIM_GROUP_SWIM_TURN_RIGHT:
    case ANIM_GROUP_TURN_LEFT:
    case ANIM_GROUP_TURN_RIGHT:
    case ANIM_GROUP_TURN_LEFT_HAND_TO_HAND:
    case ANIM_GROUP_TURN_RIGHT_HAND_TO_HAND:
    case ANIM_GROUP_TURN_LEFT_ONE_HAND:
    case ANIM_GROUP_TURN_RIGHT_ONE_HAND:
    case ANIM_GROUP_TURN_LEFT_TWO_HAND:
    case ANIM_GROUP_TURN_RIGHT_TWO_HAND:
    case ANIM_GROUP_TURN_LEFT_TWO_WIDE:
    case ANIM_GROUP_TURN_RIGHT_TWO_WIDE:
        return true;
    }
    return false;
}

// Whether a group is no attack, and so has the actions above.
static inline bool HasNoAttack(unsigned char ucGroup) {
    switch (g_aiAnimGroupAttackKind[ucGroup]) {
    case ATTACK_KIND_NONE_ONCE:
    case ATTACK_KIND_NONE:
        return true;
    }
    return false;
}

// How far a group moves the actor in one pass.
static inline short GetTravelDistance(AnimationData* pData, unsigned char ucGroup) {
    return pData->m_asApproxRootTravelDistances[ucGroup];
}

static inline void SetMovementSpeed(AnimationData* pData, float fSpeed) {
    pData->m_fMovementSpeed = fSpeed;
}

static inline void SetTiming(AnimationData* pData, int iPart, float fTiming) {
    pData->m_afTiming[iPart] = fTiming;
}

static inline void MarkPart(ActorAnimationController* pController, int iPart) {
    switch (iPart) {
    case ANIM_PART_LOWER_BODY: pController->m_pAnimationData->AddFlags(ANIM_FLAG_LOWER_BODY); break;
    case ANIM_PART_UPPER_BODY: pController->m_pAnimationData->AddFlags(ANIM_FLAG_UPPER_BODY); break;
    case ANIM_PART_LEFT_ARM: pController->m_pAnimationData->AddFlags(ANIM_FLAG_LEFT_ARM); break;
    }
}

void ActorAnimationController::SelectMovementAnimationAndUpdate(float fDeltaTime, int iUnknown) {   // 0x00540a90
    if (!m_pMobileActor) return;
    if (IsDeathGroup(m_ucAnimGroupMovement)) {
        if (m_pAnimationData->GetCurrentGroup(ANIM_PART_LOWER_BODY) != m_ucAnimGroupMovement) {
            SetMovementSpeed(m_pAnimationData, 1.0f);
            m_pAnimationData->PlayAnimationGroupForIndex(m_ucAnimGroupMovement, ANIM_PART_UPPER_BODY, ANIM_START_AT_ONCE, 0);
            m_pAnimationData->PlayAnimationGroupForIndex(m_ucAnimGroupMovement, ANIM_PART_LEFT_ARM, ANIM_START_AT_ONCE, 0);
            m_pAnimationData->PlayAnimationGroupForIndex(m_ucAnimGroupMovement, ANIM_PART_LOWER_BODY, ANIM_START_AT_ONCE, 0);
        }
    } else {
        if (IsTurnGroup(m_ucAnimGroupMovement)) {
            if (m_pMobileActor->m_cActorType == ACTOR_TYPE_PLAYER) SetMovementSpeed(m_pAnimationData, m_fSpeedMultiplier);
            else SetMovementSpeed(m_pAnimationData, 1.0f);
        } else if (m_ucAnimGroupMovement != ANIM_GROUP_NO_GROUP && !m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING)) {
            float fRate = 1.0f;
            float fSpeed;
            short sDistance;
            if (m_pMobileActor->m_cActorType == ACTOR_TYPE_CREATURE && !m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FLYING)) {
                if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
                    fSpeed = m_pMobileActor->CalculateSwimSpeed();
                    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_SWIM_WALK_BACK);
                    else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_SWIM_WALK_LEFT);
                    else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_SWIM_WALK_RIGHT);
                    else sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_SWIM_WALK_FORWARD);
                } else {
                    fSpeed = m_pMobileActor->CalculateWalkSpeed();
                    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_WALK_BACK);
                    else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_WALK_LEFT);
                    else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT)) sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_WALK_RIGHT);
                    else sDistance = GetTravelDistance(m_pAnimationData, ANIM_GROUP_WALK_FORWARD);
                }
            } else {
                fSpeed = CalculateMovementSpeed();
                sDistance = GetTravelDistance(m_pAnimationData, m_ucAnimGroupMovement);
                if (sDistance == 0 && !m_pMobileActor->Is3rdPerson()) {
                    sDistance = GetTravelDistance(m_pMobileActor->GetReference()->GetAttachedAnimationData(), m_ucAnimGroupMovement);
                }
            }
            if (!(m_pMobileActor->m_usMovementFlags & (MOVEMENT_FORWARD | MOVEMENT_BACK))) {
                // The original tests this too, and has the same factor for both.
                if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)) fSpeed *= STANDING_SPEED;
                else fSpeed *= STANDING_SPEED;
            }
            if (m_pMobileActor->GetActorBit(MOBILE_BIT_WEREWOLF) && m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)
                && !m_pMobileActor->GetActorBit(MOBILE_BIT_WEAPON_DRAWN)) {
                fSpeed *= g_pWorldController->GetFloatGameSetting(GMST_fWereWolfRunMult);
            }
            if (sDistance != 0) fRate = fSpeed / sDistance;
            fRate *= m_fSpeedMultiplier;
            if (fRate > MAX_RATE) fRate = MAX_RATE;
            else if (fRate < 0.0f) fRate = 0.0f;
            // Keeps step with the actor it follows when close by.
            if (m_pMobileActor->m_pAIPlanner) {
                AIPackage* pPackage = m_pMobileActor->m_pAIPlanner->GetActivePackage();
                if (pPackage && !pPackage->m_bDone && pPackage->m_iPackageType == AI_PACKAGE_FOLLOW) {
                    float fLeaderRate = pPackage->m_pTargetActor->GetAnimationAttachment()->m_fMovementSpeed;
                    if (fRate > fLeaderRate) {
                        float fDistance = GetPointDistance(m_pMobileActor->GetReferencePosition(), pPackage->m_pTargetActor->GetReferencePosition());
                        if (fDistance < KEEP_STEP_DISTANCE) fRate = fLeaderRate;
                        else if (fDistance < OWN_STEP_DISTANCE) fRate = (fRate - fLeaderRate) * ((fDistance - KEEP_STEP_DISTANCE) * (1.0f / (OWN_STEP_DISTANCE - KEEP_STEP_DISTANCE))) + fLeaderRate;
                    }
                }
            }
            SetMovementSpeed(m_pAnimationData, fRate);
            if (m_pMobileActor == g_pWorldController->GetMobilePlayer() && !g_pWorldController->GetMobilePlayer()->Is3rdPerson()) {
                SetMovementSpeed(g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->GetAttachedAnimationData(), fRate);
            }
            if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_MOVE_ONE_TO_ONE) SetMovementSpeed(m_pAnimationData, 1.0f);
        } else {
            SetMovementSpeed(m_pAnimationData, 1.0f);
        }

        // Starts what was chosen for each part, then moves it to the timing asked for.
        int i;
        for (i = 0; i < ANIM_PART_COUNT; i++) {
            if (m_pAnimationData->GetCurrentGroup(i) != m_akNextAnimations[i].m_ucGroup && m_akNextAnimations[i].m_iStartFlag != ANIM_START_KEEP
                && m_akNextAnimations[i].m_ucGroup != ANIM_GROUP_NO_GROUP) {
                m_pAnimationData->PlayAnimationGroupForIndex(m_akNextAnimations[i].m_ucGroup, i, m_akNextAnimations[i].m_iStartFlag, m_akNextAnimations[i].m_iLoopCount);
                if (m_akNextAnimations[i].m_iStartFlag != ANIM_START_QUEUED) MarkPart(this, i);
                if (m_akNextAnimations[i].m_iStartFlag == ANIM_START_QUEUED) m_pAnimationData->m_aiLoopCounts[i] = 0;
            }
        }
        for (i = 0; i < ANIM_PART_COUNT; i++) {
            if (m_akNextAnimations[i].m_fTiming >= 0.0f) {
                if (!HasNoAttack(m_pAnimationData->GetCurrentGroup(i))
                    || (m_pAnimationData->GetActionTiming(m_pAnimationData->GetCurrentGroup(i), ANIM_ACTION_START) <= m_akNextAnimations[i].m_fTiming
                        && m_pAnimationData->GetActionTiming(m_pAnimationData->GetCurrentGroup(i), ANIM_ACTION_STOP) >= m_akNextAnimations[i].m_fTiming)) {
                    SetTiming(m_pAnimationData, i, m_akNextAnimations[i].m_fTiming);
                    MarkPart(this, i);
                }
            }
        }
    }

    // A paralysed actor stays as it is, unless it is dying or going down.
    if (!m_pMobileActor || m_pMobileActor->m_aiEffectAttributes[EFFECT_ATTRIBUTE_PARALYZE] <= 0 || m_pMobileActor->IsDyingOrDeadAnim()
        || !m_pMobileActor->IsNotKnockedDownOrOut() || m_pMobileActor->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_KNOCKED_DOWN) {
        m_pAnimationData->Update(m_pMobileActor->m_pReference, fDeltaTime, -1.0f, 0, iUnknown);
    }

    // The block has been played: a shield that broke is taken off.
    if (m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking != ANIM_GROUP_NO_GROUP
        && m_pAnimationData->GetCurrentGroup(ANIM_PART_LEFT_ARM) != m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking) {
        if (m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking == ANIM_GROUP_SHIELD) {
            m_pMobileActor->m_kActionData.m_ucBlockingState = 0;
            if (m_pMobileActor->m_pReadiedShield && m_pMobileActor->m_pReadiedShield->m_pItemData->m_iCondition <= 0) {
                ((Actor*)m_pMobileActor->m_pReference->m_pBaseObject)->UnequipItem(m_pMobileActor->m_pReadiedShield->m_pObject, true, m_pMobileActor, true, 0);
                m_pMobileActor->m_pReference->UpdateShield();
                m_pMobileActor->m_pReadiedShield = 0;
                if (m_pMobileActor == g_pWorldController->GetMobilePlayer()) {
                    UpdateInventoryCharacterImage(0);
                    UI_UpdateInventoryWindowTitle();
                }
            }
        }
        m_pMobileActor->m_kActionData.m_ucAnimGroupBlocking = ANIM_GROUP_NO_GROUP;
    }

    switch (m_pMobileActor->m_kActionData.m_ucAnimStateAttack) {
    case ATTACK_STATE_DYING:
        if (IsDeathGroup(m_ucAnimGroupMovement) && m_pAnimationData->GetCurrentGroup(ANIM_PART_LOWER_BODY) == ANIM_GROUP_NO_GROUP) {
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_DEAD;
        }
        break;
    case ATTACK_STATE_READY:
        if (m_pAnimationData->GetCurrentGroup(m_pMobileActor->m_kActionData.m_ucAnimSectionCurrentAction)
            != m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction) {
            m_pMobileActor->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
            m_pMobileActor->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_NO_GROUP;
        }
        break;
    }
}
