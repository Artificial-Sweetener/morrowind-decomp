// MobileActor: what is left of a step after the collisions in its way.
#include <float.h>
#include <string.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/attack_state.h>
#include <game/debug.h>
#include <game/mobile_active.h>
#include <game/mobile_actor_inline.h>
#include <game/skill.h>

#define PLAYER_POSITIONS 30

// The last places the player stood, as a ring: the count of all of them, the
// newest at count % PLAYER_POSITIONS. Working names.
extern NiPoint3 g_akPlayerPositions[PLAYER_POSITIONS];   // 0x007cf3f0
extern unsigned int g_uiPlayerPositionCount;       // 0x007cf638
extern unsigned short g_usPlayerStepBackCount;     // 0x007cf63c: in a row

#define CELL_FLAG_HAS_WATER 2

// How far under the surface most actors already count as swimming.
#define SWIM_DEPTH 64.0f

// A point that is compared by a call.
struct ComparedPoint : public NiPoint3 {
    bool operator==(const NiPoint3& kOther) const;   // 0x00442270
};

static inline Actor* BaseActorOf(MobileActor* pMobile) { return (Actor*)pMobile->m_pReference->m_pBaseObject; }

bool MobileActor::IsPureSwimmer() {   // 0x00521800
    if (BaseActorOf(this)->CanSwim() && !BaseActorOf(this)->CanWalk() && !BaseActorOf(this)->CanFly()) return true;
    return false;
}

// MobileActor::IsUnderwater.
static inline bool IsSwimmingDeep(MobileActor* pActor) {
    if (!(pActor->GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER)) return false;
    float fWaterLevel = GetCurrentWaterLevel();
    float fSwimHeight = pActor->m_pReference->m_kPosition.z;
    if (fSwimHeight >= fWaterLevel) return false;
    fSwimHeight += g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (pActor->m_usHeightRescaled * 0.03125f);
    if (!pActor->IsPureSwimmer() && pActor->GetBasePositionIsUnderwater()) fWaterLevel += SWIM_DEPTH;
    if (fSwimHeight >= fWaterLevel) return false;
    return true;
}

// The next functions have working names.
static inline void CheckFootPoint(MobileActor* pActor) {
    Reference* pReference = pActor->m_pReference;
    if (_isnan(pReference->m_kPosition.x)) {
        ReportWarning("footpoint qnan %s", pActor->m_pReference->m_pBaseObject->GetObjectID());
    }
}

static inline void RememberPosition(MobileActor* pActor) {
    pActor->m_kLastGoodPosition = pActor->m_pReference->m_kPosition;
}

static inline bool IsAtPosition(NiPoint3* pkPositions, unsigned int uiCount, Reference* pReference) {
    NiPoint3& kNewest = pkPositions[uiCount % PLAYER_POSITIONS];
    return (ComparedPoint&)kNewest == pReference->m_kPosition;
}

static inline float GetProgress(Skill* pSkill, int iAction) {
    float fProgress = pSkill->m_afProgressActions[iAction];
    return fProgress;
}

// NOT MATCHING YET (0x00522c00): MobileActor::IsStillBlocked, 1454 of 1489 bytes.
// It gathers the collisions once more with no velocity and tests the way the
// actor took against each normal. The blocks are right; the original keeps the
// flattened normal's x on the x87 stack where every version tried so far stores
// it.

// Moves the actor, remembers where it got to, or takes it back when it is stuck
// there, and works out whether it now falls, slides or swims.
void MobileActor::ResolveCollisions() {   // 0x00525230
    if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FALLING) {
        return;
    }
    if (!IsActiveInline()) return;
    bool bWasSliding = GetMovementBit(MOVEMENT_BIT_SLIDING);
    bool bWasFalling = GetMovementBit(MOVEMENT_BIT_FALLING);
    if (!GetMovementBit(MOVEMENT_BIT_SWIMMING) && !GetMovementBit(MOVEMENT_BIT_FLYING)) m_uiActorFlags |= MOBILE_FLAG_ON_LAND;
    else m_uiActorFlags &= ~MOBILE_FLAG_ON_LAND;
    SetActorFlags(2, false);
    m_kCollision1D4.m_bValid = false;
    memset(m_apMoreCollidingReferences, 0, sizeof(m_apMoreCollidingReferences));

    MobileObject::ResolveCollisions();
    bool bBlocked = IsStillBlocked();
    int iCount = m_ucCountCollisionResults;
    for (int i = 0; i < iCount; i++) {
        Collision* pCollision = &m_pCollisions[i];
        pCollision->m_bValid = false;
    }
    m_ucCountCollisionResults = 0;

    if (!bBlocked) {
        if (IsPureSwimmer()) {
            if (IsSwimmingDeep(this)) {
                CheckFootPoint(this);
                RememberPosition(this);
            }
        } else {
            CheckFootPoint(this);
            if (m_cActorType == ACTOR_TYPE_PLAYER && !IsAtPosition(g_akPlayerPositions, g_uiPlayerPositionCount, m_pReference)) {
                g_uiPlayerPositionCount++;
                g_akPlayerPositions[g_uiPlayerPositionCount % PLAYER_POSITIONS] = m_pReference->m_kPosition;
            }
            RememberPosition(this);
        }
    } else {
        StepBack();
        if (m_cActorType == ACTOR_TYPE_PLAYER) g_usPlayerStepBackCount++;
        UpdateLighting();
    }
    if (!bBlocked && m_cActorType == ACTOR_TYPE_PLAYER) g_usPlayerStepBackCount = 0;

    m_uiActorFlags &= ~MOBILE_FLAG_MOVEMENT_CHANGED;
    if ((GetMovementBit(MOVEMENT_BIT_FALLING) && !bWasFalling) || (!GetMovementBit(MOVEMENT_BIT_FALLING) && bWasFalling)
        || (GetMovementBit(MOVEMENT_BIT_SLIDING) && !bWasSliding) || (!GetMovementBit(MOVEMENT_BIT_SLIDING) && bWasSliding)
        || (GetMovementBit(MOVEMENT_BIT_SWIMMING) && !IsSwimmingDeep(this)) || (!GetMovementBit(MOVEMENT_BIT_SWIMMING) && IsSwimmingDeep(this))) {
        m_uiActorFlags |= MOBILE_FLAG_MOVEMENT_CHANGED;
        m_usNextMovementFlags = m_usMovementFlags;
        if (GetMovementBit(MOVEMENT_BIT_FALLING) && !bWasFalling) m_usNextMovementFlags = m_usMovementFlags | MOVEMENT_FALLING;
        else if (!GetMovementBit(MOVEMENT_BIT_FALLING) && bWasFalling) m_usNextMovementFlags = m_usMovementFlags & ~MOVEMENT_FALLING;
        if (GetMovementBit(MOVEMENT_BIT_SLIDING) && !bWasSliding) m_usNextMovementFlags |= MOVEMENT_SLIDING;
        else if (!GetMovementBit(MOVEMENT_BIT_SLIDING) && bWasSliding) m_usNextMovementFlags &= ~MOVEMENT_SLIDING;
        if (!GetMovementBit(MOVEMENT_BIT_SWIMMING) && IsSwimmingDeep(this)) m_usNextMovementFlags |= MOVEMENT_SWIMMING;
        else if (GetActorBit(MOBILE_BIT_GROUND_COLLISION) || (GetMovementBit(MOVEMENT_BIT_SWIMMING) && !IsSwimmingDeep(this))) m_usNextMovementFlags &= ~MOVEMENT_SWIMMING;
    }

    if (m_cActorType == ACTOR_TYPE_PLAYER && GetMovementBit(MOVEMENT_BIT_JUMPING) && m_pActorAnimationController->m_iShouldJump == 2) {
        MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
        pPlayer->ExerciseSkill(SKILL_ACROBATICS, GetProgress(g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_ACROBATICS), 0));
        m_pActorAnimationController->m_iShouldJump = 0;
    } else if (m_pActorAnimationController->m_iShouldJump > 0) {
        m_pActorAnimationController->m_iShouldJump = 0;
    }
}
