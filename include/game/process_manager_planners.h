// ProcessManager's inline member that takes a planner out of the simulation.
#ifndef GAME_PROCESS_MANAGER_PLANNERS_H
#define GAME_PROCESS_MANAGER_PLANNERS_H

#include <game/ai_planner.h>
#include <game/mob_manager.h>

inline void ProcessManager::RemovePlanner(AIPlanner* pPlanner) {
    if (pPlanner) {
        pPlanner->EnterLeaveSimulation(false);
        pPlanner->ResetCollisionGroup();
        m_kCriticalSection.Enter("ProcessManager::RemovePlanner");
        m_kAIPlanners.RemoveData(pPlanner);
        m_kPlannerQueue.RemoveData(pPlanner);
        m_kCriticalSection.Leave();
        delete pPlanner;
    }
}

#endif // GAME_PROCESS_MANAGER_PLANNERS_H
