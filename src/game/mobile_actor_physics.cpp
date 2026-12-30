// MobileActor: what follows an actor around after each step.
#include <game/actor.h>
#include <game/ai_behavior.h>
#include <game/actor_animation_controller.h>
#include <game/attack_state.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/node_transform.h>
#include <game/point_argument.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

#define CELL_SHIFT 13             // a cell is 8192 units wide
#define CELL_FLAG_HAS_WATER 2

// Set when the references to collide with are out of date. Working name.
enum { MOBILE_BIT_COLLISION_REFERENCES_OLD = 6 };

static inline int ToCell(float f) { return (int)f >> CELL_SHIFT; }

static inline bool IsOnlySwimmer(MobileActor* pActor) {
    return ((Actor*)pActor->m_pReference->m_pBaseObject)->CanSwim() && !((Actor*)pActor->m_pReference->m_pBaseObject)->CanWalk()
        && !((Actor*)pActor->m_pReference->m_pBaseObject)->CanFly();
}

// MobileActor::GetBasePositionIsUnderwater, which IsSwimmingDeep calls.
static inline bool IsWading(MobileActor* pActor) {
    if (pActor->GetCell()) {
        Cell* pCell = pActor->GetCell();
        if (pCell->m_uiCellFlags & CELL_FLAG_HAS_WATER) {
            Reference* pReference = pActor->m_pReference;
            if (GetCurrentWaterLevel() > pReference->m_kPosition.z) return true;
        }
    }
    return false;
}

// MobileActor::IsUnderwater.
static inline bool IsSwimmingDeep(MobileActor* pActor, float fDepth) {
    if (!(pActor->GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER)) return false;
    float fWaterLevel = GetCurrentWaterLevel();
    float fSwimHeight = pActor->m_pReference->m_kPosition.z;
    if (fSwimHeight >= fWaterLevel) return false;
    fSwimHeight += g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (pActor->m_usHeightRescaled * 0.03125f);
    if (!IsOnlySwimmer(pActor) && pActor->GetBasePositionIsUnderwater()) fWaterLevel += fDepth;
    if (fSwimHeight >= fWaterLevel) return false;
    return true;
}

// Moves the model along, and keeps up the cell, the references to collide with
// and the rings an actor makes that wades. An actor out of the simulation goes
// through it only while it falls down or lies dead.
void MobileActor::PhysicsC() {   // 0x00523da0
    if (!IsActiveInline() && m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FALLING) return;
    if (!m_pReference->m_spSceneNode) return;
    CopyPoint(&NODE_TRANSFORM(m_pReference->m_spSceneNode)->m_kLocalPosition, &m_pReference->m_kPosition);

    int iOldX, iOldY;
    GetCellCoordinates(&iOldX, &iOldY);
    int iX = ToCell(m_pReference->m_kPosition.x);
    int iY = ToCell(m_pReference->m_kPosition.y);
    if (iX != iOldX || iY != iOldY) {
        m_sCellX = iX;
        m_sCellY = iY;
        SetCell(0);
        if (!m_pReference->m_spSceneNode) return;
    }
    if (m_pActorAnimationController) m_pActorAnimationController->VirtualSlot08();

    int iSubCellX, iSubCellY;
    IteratedList* pReferences = g_pDataHandler->GetCollisionReferenceList(&GetReferencePosition()->x, &iSubCellX, &iSubCellY);
    if (m_sCollisionSubCellX != iSubCellX || m_sCollisionSubCellY != iSubCellY || GetActorBit(MOBILE_BIT_COLLISION_REFERENCES_OLD)) {
        ResetCollisionGroup();
        m_sCollisionSubCellX = iSubCellX;
        m_sCollisionSubCellY = iSubCellY;
        AddCollisionReferences(pReferences);
    }

    if (!IsWading(this) || IsSwimmingDeep(this, -10.0f)) return;
    WaterController* pWater = g_pDataHandler->m_pWaterController;
    if (pWater->m_bUsePixelShader) return;
    if (m_cActorType == ACTOR_TYPE_CREATURE) {
        pWater->CreateRipple(GetReference()->m_kPosition.x, GetReference()->m_kPosition.y, 1.0f, 1.0f, false);
    } else {
        Actor* pNPC = ((MobileNPC*)this)->m_pNPCInstance;
        pWater->CreateRipple(GetReference()->m_kPosition.x, GetReference()->m_kPosition.y,
            m_pReference->GetScale() * pNPC->GetRace()->GetWeightScale(pNPC->IsFemale()), 1.0f, false);
    }
}
