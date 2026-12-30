// MobManager: putting a reference into the simulation.
#include <game/ai_planner.h>
#include <game/attack_state.h>
#include <game/critical_section.h>
#include <game/data_handler.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <ni/NiCollisionGroup.h>
#include <ni/NiNode.h>

// Gives the reference a mobile if it has none, then adds it to the AI planners (an
// actor) and to the moving colliders. While a game loads or saves, a dead actor
// that neither swims nor flies leaves the simulation instead.
void MobManager::AddMob(Reference* pReference) {   // 0x005636a0
    if (!pReference || !pReference->m_spSceneNode || pReference->GetDeleted() || pReference->GetDisabled()) return;
    PhysicalObject* pBase = pReference->m_pBaseObject;
    MobileObject* pMobile = pReference->GetAttachedMobileObject();
    if (!pMobile) {
        pMobile = pReference->SetMobile(CreateMobile(pReference, true));
        if (!pMobile) return;
    }
    if (pMobile->IsActor() && ((MobileActor*)pMobile)->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        && !pMobile->GetMovementBit(MOVEMENT_BIT_SWIMMING) && !pMobile->GetMovementBit(MOVEMENT_BIT_FLYING)
        && g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) {
        pMobile->EnterLeaveSimulation(false);
        return;
    }
    switch (pBase->m_kObjectType.Get()) {
    case OBJECT_TYPE_CREATURE:
    case OBJECT_TYPE_NPC: {
        MobileActor* pActor = (MobileActor*)pReference->GetAttachedMobileObject();
        if (!pActor->m_pReference) pActor->SetReference(pReference);
        m_pProcessManager->AddPlanner(pActor);
        pActor->m_iSettleFrames = 1;
        pActor->m_uiActorFlags &= ~(1 << MOBILE_BIT_GROUND_COLLISION);
        pActor->m_pCollidingReference = 0;
        break;
    }
    }
    m_kCriticalSectionMobs.Enter("MobManager::AddMob(pMovingCollisions)");
    if (!m_pMobCollisionGroup->ContainsCollider(pReference->m_spSceneNode)) {
        m_pMobCollisionGroup->AddCollider(pReference->m_spSceneNode, -1, 1);
    }
    m_kCriticalSectionMobs.Leave();
}
