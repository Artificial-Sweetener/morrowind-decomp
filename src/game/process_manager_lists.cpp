// TES3::ProcessManager: choosing the actors whose AI runs this frame.
#include <game/ai_package.h>
#include <game/mobile_active.h>
#include <game/process_manager_planners.h>

static inline void AppendPlanner(AIPlanner** apPlanners, int& iCount, AIPlanner* pPlanner) {
    if (iCount < 500) apPlanners[iCount++] = pPlanner;
}

static inline bool IsCorpse(MobileActor* pMobile) {
    return pMobile->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD;
}

// Everyone near, in combat or busy with a package runs each frame. Of those far
// away with nothing to do but wander, at most half run, and none two frames in a
// row. A planner that has to wait notes the time of the frame it missed.
void ProcessManager::FillProcessLists(float fDeltaTime) {   // 0x00571190
    AIPlanner* apFar[500];
    m_kCriticalSection.Enter("ProcessManager::FillProcessLists");
    m_iActivePlannerCount = 0;
    IteratedList::Node* pNode = m_kAIPlanners.GetFirst();
    int iFar = 0;
    for (; pNode; pNode = m_kAIPlanners.GetNext()) {
        AIPlanner* pPlanner = (AIPlanner*)pNode->m_pData;
        if (!pPlanner->m_pMobileActor) {
            RemovePlanner(pPlanner);
        } else if (pPlanner) {
            MobileActor* pMobile = pPlanner->m_pMobileActor;
            // The planner's actor again: through pMobile, VC6 would keep the flags.
            if (pPlanner->m_pMobileActor->IsActiveInline() || IsCorpse(pMobile)) {
                if (pMobile->m_fSimulationDistance > m_fAIDistance && !pMobile->GetActorBit(MOBILE_BIT_IN_COMBAT)
                    && !pMobile->GetActorBit(20)) {
                    AIPackage* pPackage = pPlanner->GetActivePackage();
                    if (pPackage && pPackage->m_iPackageType != AI_PACKAGE_WANDER && pPackage->m_iPackageType != AI_PACKAGE_NONE) {
                        AppendPlanner(m_apActivePlanners, m_iActivePlannerCount, pPlanner);
                    } else {
                        AppendPlanner(apFar, iFar, pPlanner);
                    }
                } else {
                    AppendPlanner(m_apActivePlanners, m_iActivePlannerCount, pPlanner);
                }
            }
        }
    }

    // m_kPlannerQueue still holds the planners that ran last frame.
    PooledList::Node* pQueued = m_kPlannerQueue.m_pHead;
    while (pQueued) ((AIPlanner*)m_kPlannerQueue.GetNextData(pQueued))->m_fDeltaTime = 0.0f;
    int iHalf = (iFar + 1) / 2;
    int iAdded = 0;
    for (int i = 0; i < iFar; i++) {
        AIPlanner* pPlanner = apFar[i];
        PooledList::Node* pFound = m_kPlannerQueue.Find(pPlanner, 0);
        if (pFound) {
            ((AIPlanner*)m_kPlannerQueue.Remove(pFound))->m_fDeltaTime = fDeltaTime;
        } else if (iAdded < iHalf) {
            iAdded++;
            AppendPlanner(m_apActivePlanners, m_iActivePlannerCount, pPlanner);
        } else {
            pPlanner->m_fDeltaTime = fDeltaTime;
        }
    }
    m_kPlannerQueue.FreeBlocks();
    for (int j = 0; j < m_iActivePlannerCount; j++) m_kPlannerQueue.AddHead(m_apActivePlanners[j]);
    m_kCriticalSection.Leave();
}
