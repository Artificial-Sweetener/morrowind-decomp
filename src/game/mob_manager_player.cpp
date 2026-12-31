// MobManager: putting the player into the simulation.
#include <game/critical_section.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <ni/NiCollisionGroup.h>
#include <ni/NiNode.h>

// The ternary gives VC6 the original register allocation for the player lookups.
static inline MobilePlayer* GetPlayerIfPresent(const ProcessManager& kProcess) {
    return kProcess.m_pMobilePlayer ? kProcess.m_pMobilePlayer : 0;
}

void MobManager::AddPlayerAsCollider() {   // 0x00563640
    if (GetPlayerIfPresent(*m_pProcessManager)) {
        m_kCriticalSectionMobs.Enter("MobManager::AddPlayerAsCollider");
        if (!m_pMobCollisionGroup->ContainsCollider(GetPlayerIfPresent(*m_pProcessManager)->m_pReference->GetSceneGraphNode())) {
            m_pMobCollisionGroup->AddCollider(GetPlayerIfPresent(*m_pProcessManager)->m_pReference->m_spSceneNode, -1, 1);
        }
        m_kCriticalSectionMobs.Leave();
    }
}

void MobManager::AddPlayerToSimulation() {   // 0x005635d0
    m_pProcessManager->CreatePlayer();
    AddPlayerAsCollider();
    GetPlayerIfPresent(*m_pProcessManager)->Simulate();
    m_pProcessManager->CheckPlayerDist();
}
