// MobileActor::HandleMovementCollision: keeps an actor on the ground.
#include <float.h>
#include <game/ai_behavior.h>
#include <game/ai_position.h>
#include <game/attack_state.h>
#include <game/audio_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/mobile_actor_inline.h>
#include <game/ni_pick.h>
#include <game/reference.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

#define PLAYER_POSITIONS 30
#define CELL_FLAG_HAS_WATER 2

// The last places the player stood, as a ring: the count of all of them, the
// newest at count % PLAYER_POSITIONS. Working names.
extern NiPoint3 g_akPlayerPositions[PLAYER_POSITIONS];   // 0x007cf3f0
extern unsigned int g_uiPlayerPositionCount;             // 0x007cf638

static inline void PlayLandingSound(MobileActor* pActor, Sound* pSound) {
    AudioController* pAudio = g_pWorldController->m_pAudioController;
    g_pDataHandler->AddSound(pSound, pActor->m_pReference, 0, pAudio->m_ucVolumeFootsteps * pAudio->m_ucVolumeMaster / 250, 1.0f, false, 0);
}

// Stands on the ground, and not on another object.
static inline void SetOnGround(MobileActor* pActor) {
    pActor->m_uiActorFlags |= MOBILE_FLAG_GROUND_COLLISION;
    pActor->m_pCollidingReference = 0;
}

static inline void CheckFootPoint(MobileActor* pActor) {
    Reference* pReference = pActor->m_pReference;
    if (_isnan(pReference->m_kPosition.x)) {
        ReportWarning("footpoint qnan %s", pActor->m_pReference->m_pBaseObject->GetObjectID());
    }
}

static inline void RememberPosition(MobileActor* pActor) {
    pActor->m_kLastGoodPosition = pActor->m_pReference->m_kPosition;
}

// bForce: also when nothing moved the actor, however far it is from the ground.
void MobileActor::HandleMovementCollision(bool bForce) {   // 0x005259f0
    if (g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) {
        m_iSettleFrames = 0;
        return;
    }
    if (!bForce) {
        if (!IsActiveInline()) return;
        if (!g_pWorldController->m_bCollisionEnabled) return;
        if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP &&
            m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FALLING) {
            return;
        }
        if (!GetActorBit(3) && !m_ucCountCollisionResults) return;
    }
    m_uiActorFlags &= ~MOBILE_FLAG_GROUND_COLLISION;

    Cell* pCell = m_cActorType == ACTOR_TYPE_PLAYER ? g_pDataHandler->GetCurrentCell() : m_pReference->GetCell();
    if (pCell) {
        Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
        if (pInterior && pCell != pInterior) {
            const char* pcActor = m_pReference->m_pBaseObject->GetObjectID();
            DebugTrace("Actor '%s' in cell '%s' trying to clamp in cell '%s'!", pcActor, pCell->GetObjectID(), pInterior->GetObjectID());
            return;
        }
    }

    // What walks on water stands just under its surface.
    if (m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING &&
        IsAboveWaterSurface(this) && pCell) {
        SetFootHeight(pCell->GetWaterLevel() - 1.0f);
        if (!GetMovementBit(MOVEMENT_BIT_FLYING)) {
            SetOnGround(this);
            WaterImpact(false);
            SetWalking(true);
            JumpingFalling(false);
        }
    }

    if (m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FALLING) {
        g_kCollisionResolver.ClampFalling(this, bForce);
    } else if (m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FLOATING_UP) {
        g_kCollisionResolver.ClampSwimming(this, bForce);
    } else {
        int iMovement = GetPrimaryMovementFlag(m_usMovementFlags);
        bool bObserveAppCullFlag = g_kMobPick.m_bObserveAppCullFlag;
        g_kMobPick.m_bObserveAppCullFlag = false;
        switch (iMovement) {
        case MOVEMENT_JUMPING:
            g_kCollisionResolver.ClampJumping(this, bForce);
            break;
        case MOVEMENT_SWIMMING:
            g_kCollisionResolver.ClampSwimming(this, bForce);
            break;
        case MOVEMENT_FLYING:
            g_kCollisionResolver.ClampFlying(this, bForce);
            break;
        default:
            g_kCollisionResolver.ClampWalking(this, bForce);
            break;
        case MOVEMENT_SLIDING:
            g_kCollisionResolver.ClampFalling(this, bForce);
            break;
        case MOVEMENT_FALLING:
            g_kCollisionResolver.ClampFalling(this, bForce);
            break;
        }
        g_kMobPick.m_bObserveAppCullFlag = bObserveAppCullFlag;
    }

    // Out of the ground, outside.
    if (!g_pDataHandler->m_pCurrentInteriorCell) {
        float fLandHeight;
        g_pDataHandler->GetLandHeightAtPosition(&m_pReference->m_kPosition, &fLandHeight);
        if (fLandHeight > m_pReference->m_kPosition.z) {
            SetFootHeight(fLandHeight + 2.0f);
            if (!GetMovementBit(MOVEMENT_BIT_FLYING) && !GetMovementBit(MOVEMENT_BIT_SWIMMING)) SetOnGround(this);
        }
    }

    if (GetActorBit(MOBILE_BIT_GROUND_COLLISION)) {
        if ((GetMovementBit(MOVEMENT_BIT_FALLING) || GetMovementBit(MOVEMENT_BIT_JUMPING)) && m_cActorType != ACTOR_TYPE_CREATURE) {
            if (FindCell(this) && (GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER) && m_pReference->m_kPosition.z < GetCurrentWaterLevel()) {
                PlayLandingSound(this, g_pWorldController->m_pSoundDefaultLandWater);
            } else {
                PlayLandingSound(this, g_pWorldController->m_pSoundDefaultLand);
            }
        }
        if (GetMovementBit(MOVEMENT_BIT_FALLING)) JumpingFalling(false);
        if (GetMovementBit(MOVEMENT_BIT_JUMPING)) SetJumping(false);
        if (!GetMovementBit(MOVEMENT_BIT_SLIDING)) m_afVelocity[2] = 0.0f;
    }

    if (bForce) {
        CheckFootPoint(this);
        RememberPosition(this);
        if (m_cActorType == ACTOR_TYPE_PLAYER) {
            for (int i = 0; i < PLAYER_POSITIONS; i++) g_akPlayerPositions[i] = NiPoint3::ZERO;
            g_uiPlayerPositionCount = 0;
            g_akPlayerPositions[0] = m_pReference->m_kPosition;
        }
    }
}
