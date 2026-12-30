// TES3::ProcessManager: the actors, when an hour passes in a menu.
#include <float.h>
#include <new>
#include <game/actor.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mob_manager.h>
#include <game/mobile_active.h>
#include <game/path_search_node.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/vector3.h>

float GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);   // 0x0053ad70

// Inline accessors, each of them a call site for the inlining budget. With fewer,
// VC6 expands list functions that the original calls.
static inline bool IsDone(AIPackage* pPackage) { return pPackage->m_bDone; }
static inline bool IsRepeating(AIPackage* pPackage) { return pPackage->m_bReset; }
static inline Reference* GetTargetReference(AIPackage* pPackage) { return ((AIPackageActivate*)pPackage)->m_pTargetReference; }
static inline const NiPoint3& GetStayPoint(AIPackage* pPackage) { return ((AIPackageTravel*)pPackage)->m_kStayPoint; }
static inline void SetCurrentPackageIndex(AIPlanner* pPlanner, int iIndex) { pPlanner->m_iCurrentPackageIndex = iIndex; }
static inline void SetSettleFrames(MobileActor* pMobile, int iFrames) { pMobile->m_iSettleFrames = iFrames; }
static inline void ClearGroundCollision(MobileActor* pMobile) { pMobile->m_uiActorFlags &= ~(1 << MOBILE_BIT_GROUND_COLLISION); }
static inline void SetCollidingReference(MobileActor* pMobile, Reference* pReference) { pMobile->m_pCollidingReference = pReference; }

// Puts every simulated actor where its package would have taken it in an hour. A
// package that is over makes way for the next one. An actor that wanders goes to a
// random path grid point in its range if there is a way to it.
void ProcessManager::UpdateAIOneHour() {   // 0x0056fcd0
    m_kCriticalSection.Enter("ProcessManager::UpdateAIOneHour");
    IteratedList::Node* pCursor = m_kAIPlanners.m_pCursor;
    for (IteratedList::Node* pNode = m_kAIPlanners.GetFirst(); pNode; pNode = m_kAIPlanners.GetNext()) {
        AIPlanner* pPlanner = (AIPlanner*)pNode->m_pData;
        if (!pPlanner) continue;
        MobileActor* pMobile = pPlanner->m_pMobileActor;
        if (!pMobile || !pMobile->IsActiveInline()) continue;
        pMobile->m_sGreetDuration = 0;
        if (pPlanner->GetPackageCount()) {
            AIPackage* pPackage = pPlanner->GetActivePackage();
            if (pPackage) {
                bool bFinished = false;
                switch (pPackage->m_iPackageType) {
                case AI_PACKAGE_WANDER: {
                    pPackage->IsDurationOver();   // sets m_bDone
                    NiPoint3* pStart = pPackage->m_pStartPosition;
                    Vector3 kStart = GetPointOrOrigin(pStart);
                    unsigned int uiDistance = pPackage->m_iDistance;
                    if (pPackage->m_bDone) {
                        if (kStart.x != FLT_MAX) pMobile->SetPosition((float*)&kStart);
                        bFinished = true;
                    } else if (uiDistance > 0 && ((Actor*)pMobile->m_pReference->m_pBaseObject)->CanWalk()) {
                        Cell* pCell = pMobile->GetCell();
                        PathGrid* pGrid = pCell->GetPathGrid();
                        if (pGrid && pGrid->m_usNodeCount) {
                            IteratedList* pNodes = &pGrid->m_kNodes;
                            std::list<WorldPoint> kPoints;
                            WorldPoint kTarget;
                            kTarget = NiPoint3::ZERO;
                            kTarget.x = FLT_MAX;
                            float fCellX = 0.0f;
                            float fCellY = 0.0f;
                            if (!g_pDataHandler->m_pCurrentInteriorCell) {
                                fCellX = (float)(pCell->GetExteriorGridX() << 13);
                                fCellY = (float)(pCell->GetExteriorGridY() << 13);
                            }
                            for (IteratedList::Node* pGridNode = pNodes->GetFirst(); pGridNode; pGridNode = pNodes->GetNext()) {
                                PathGridNode* pPoint = (PathGridNode*)pGridNode->m_pData;
                                if (!pPoint) continue;
                                kTarget = pPoint->GetPosition();
                                kTarget.x += fCellX;
                                kTarget.y += fCellY;
                                if ((unsigned int)GetDistance(&kTarget, (NiPoint3*)&kStart) <= uiDistance) kPoints.push_back(kTarget);
                            }
                            if (kPoints.size()) {
                                // Counts from one, so when the roll is 0 the actor stays.
                                unsigned int uiPick = TES3_Rand(0) % kPoints.size();
                                unsigned int ui = 0;
                                for (std::list<WorldPoint>::iterator it = kPoints.begin(); it != kPoints.end(); ++it) {
                                    if (++ui == uiPick) {
                                        kTarget = *it;
                                        AIPath* pPath = new AIPath;
                                        pPath->SetActor(pMobile);
                                        pPath->SetTarget(0);
                                        pPath->Start(pGrid, pCell);
                                        NiPoint3* pPosition = pMobile->GetReferencePosition();
                                        float fFromX = pPosition->x;
                                        float fFromY = pPosition->y;
                                        float fFromZ = pPosition->z;
                                        if (pPath->FindPath((int)fFromX, (int)fFromY, (int)fFromZ,
                                                            (int)kTarget.x, (int)kTarget.y, (int)kTarget.z)) {
                                            pMobile->SetPosition((float*)&kTarget);
                                        } else if (((Actor*)pMobile->m_pReference->GetBaseObject())->CanWalk()
                                                   && pMobile->GetBasePositionIsUnderwater()) {
                                            pMobile->SetPosition((float*)&kTarget);
                                        }
                                        delete pPath;
                                        kPoints.clear();
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
                case AI_PACKAGE_ESCORT:
                case AI_PACKAGE_FOLLOW:
                    pPackage->IsDurationOver();
                    if (IsDone(pPackage)) {
                        pPackage->Finalize();
                        bFinished = true;
                    }
                    break;
                case AI_PACKAGE_ACTIVATE:
                    pMobile->SetPosition((float*)&GetTargetReference(pPackage)->m_kPosition);
                    bFinished = true;
                    break;
                case AI_PACKAGE_TRAVEL: {
                    Vector3 kDestination = GetStayPoint(pPackage);
                    pMobile->SetPosition((float*)&kDestination);
                    bFinished = true;
                    break;
                }
                }
                if (bFinished) {
                    unsigned short usIndex = pPlanner->GetCurrentPackageIndex();
                    if (usIndex > -1) {   // always
                        if (IsRepeating(pPackage)) {
                            pPackage->SetDone(false);
                            pPackage->m_bStarted = false;
                        } else {
                            pPlanner->RemovePackage(usIndex);
                            usIndex--;
                        }
                        usIndex++;
                        if (usIndex >= (unsigned short)pPlanner->GetPackageCount()) SetCurrentPackageIndex(pPlanner, 0);
                        else SetCurrentPackageIndex(pPlanner, (short)usIndex);
                    }
                }
            } else {
                ResetActor(pMobile);
            }
        }
        if (!pMobile->IsPureSwimmer() && pMobile->GetMovementSwimming() && !pMobile->IsUnderwater(64.0f)) pMobile->WaterImpact(false);
        SetSettleFrames(pMobile, 1);
        ClearGroundCollision(pMobile);
        SetCollidingReference(pMobile, 0);
    }
    m_kAIPlanners.m_pCursor = pCursor;
    m_kCriticalSection.Leave();
}
