// MobileActor: what is left of a step after the collisions in its way.
#include <float.h>
#include <string.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/attack_state.h>
#include <game/collision_step.h>
#include <game/debug.h>
#include <game/mobile_active.h>
#include <game/mobile_actor_inline.h>
#include <game/ni_matrix.h>
#include <game/skill.h>
#include <ni/NiNode.h>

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

// Local translation in the scene node, also used by the Move commands.
struct CollisionNodeTransform {
    char m_pad00[0x30];
    NiPoint3 m_kTranslate;   // +0x30
};
MW_ASSERT_OFFSET(CollisionNodeTransform, m_kTranslate, 0x30);

// The contact tests expand both the length and the normalization.
struct ContactVector : public NiPoint3 {
    ContactVector(const NiPoint3& kPoint) {
        x = kPoint.x;
        y = kPoint.y;
        z = kPoint.z;
    }

    float Dot(const NiPoint3& kOther) const { return x * kOther.x + y * kOther.y + z * kOther.z; }

    float Magnitude() const {
        float fSquared = y * y;
        fSquared += x * x;
        fSquared += z * z;
        return (float)sqrt(fSquared);
    }

    void Normalize() {
        float fLength = (float)sqrt(x * x + y * y + z * z);
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x *= fInverse;
            y *= fInverse;
            z *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
};

// Access the packed components through the collision to keep one pointer in the loop.
static inline NiPoint3 GetContactNormal(const Collision& kHit) {
    NiPoint3 kNormal;
    kNormal.x = kHit.m_kNormal.m_sX * (1.0f / 32767.0f);
    kNormal.y = kHit.m_kNormal.m_sY * (1.0f / 32767.0f);
    kNormal.z = kHit.m_kNormal.m_sZ * (1.0f / 32767.0f);
    return kNormal;
}

// Check the actor at the end of its step with the scene node at rest.
bool MobileActor::IsStillBlocked() {   // 0x00522c00
    if (!GetActorBit(MOBILE_BIT_COLLISION_ACTIVE) || !g_pWorldController->m_bCollisionEnabled) return false;
    if (IsPureSwimmer()) {
        Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
        float fWaterLevel = 0.0f;
        if (pInterior && (pInterior->m_uiCellFlags & CELL_FLAG_HAS_WATER)) fWaterLevel = pInterior->GetWaterLevel();
        if (fWaterLevel - g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (m_usHeightRescaled * 0.03125f)
            < m_kLastGoodPosition.z) return false;
    }

    NiNode* pNode = m_pReference->m_spSceneNode;
    NiPoint3 kVelocity = GetNodeVelocity(pNode);
    NiPoint3& kTranslate = ((CollisionNodeTransform*)pNode)->m_kTranslate;
    NiPoint3 kPosition;
    kPosition = kTranslate;
    int iBlocking = (unsigned short)m_sBlockingCollisions;
    pNode->SetVelocity(NiPoint3::ZERO);
    CopyPoint(&kTranslate, &m_pReference->m_kPosition);
    pNode->Update(0.0f, false, false);
    pNode->UpdateCollisionData();
    GatherCollisions(0.0f);
    pNode->SetVelocity(kVelocity);
    CopyPoint(&kTranslate, &kPosition);
    m_sBlockingCollisions = (short)iBlocking;

    bool bBlocked = false;
    NiPoint3 kBlockingNormal;
    kBlockingNormal = NiPoint3::ZERO;
    if (m_ucCountCollisionResults > 0) {
        CollisionVector kDirection;
        kDirection = NiPoint3::ZERO;
        if (GetActorBit(3) || GetMovementBit(MOVEMENT_BIT_JUMPING)) {
            kDirection.x = m_afImpulseVelocity[0];
            kDirection.y = m_afImpulseVelocity[1];
            kDirection.z = m_afImpulseVelocity[2];
            kDirection.Unitize();
        }
        if (kDirection.x == NiPoint3::ZERO.x && kDirection.y == NiPoint3::ZERO.y && kDirection.z == NiPoint3::ZERO.z) {
            kDirection.x = 0.0f;
            kDirection.y = 1.0f;
            kDirection.z = 0.0f;
            kDirection = GetOrientation() * kDirection;
        }

        ContactVector kPrevious(NiPoint3::ZERO);
        int iCount = m_ucCountCollisionResults;
        for (int i = 0; i < iCount; i++) {
            const Collision& kHit = m_pCollisions[i];
            if (!kHit.m_bValid) continue;
            if (!kHit.m_ucProcessingState && !GetMovementBit(MOVEMENT_BIT_FLYING)) continue;
            if (kHit.m_ucCollisionType == COLLISION_TYPE_AVOID) continue;
            if (kHit.m_ucProcessingState == 1 && GetMovementBit(MOVEMENT_BIT_FALLING)
                && fabs(kVelocity.x) > 2.0 && fabs(kVelocity.y) > 2.0) continue;

            NiPoint3 kNormal = GetContactNormal(kHit);
            float fDot = kNormal.x * kDirection.GetX() + kNormal.y * kDirection.GetY() + kNormal.z * kDirection.GetZ();
            if (kHit.m_kVelocity.z < 0.0f || kHit.m_ucCollisionType == COLLISION_TYPE_TERRAIN) {
                // Unpacking again lets VC6 share the calculation and keep X on the x87 stack.
                ContactVector kUnit(GetContactNormal(kHit));
                kUnit.Normalize();
                if (kPrevious.Magnitude() != 0.0f && kPrevious.Dot(kUnit) < 0.05 && fDot < 0.01f) {
                    bBlocked = true;
                    SetSlopeSliding(false);
                    break;
                }
                kPrevious = kUnit;
                if (kHit.m_ucCollisionType == COLLISION_TYPE_TERRAIN) continue;
            }
            if (fDot < 0.01f) {
                bBlocked = true;
                NiPoint3 kUnpacked;
                kHit.m_kNormal.Unpack(kUnpacked);
                NiPoint3 kCopy;
                CopyPoint(&kCopy, &kUnpacked);
                kBlockingNormal = kCopy;
                break;
            }
        }
    }
    if (bBlocked && m_cActorType != ACTOR_TYPE_PLAYER && !m_kCollision1D4.m_bValid) {
        m_kCollision1D4.m_bValid = true;
        m_kCollision1D4.m_kNormal.Pack(kBlockingNormal);
        m_sBlockingCollisions++;
    }
    return bBlocked;
}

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
