// TES3::AIPackage: what each kind does every frame.
#include <float.h>
#include <new>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/mobile_active.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/vector3.h>
#include <game/world_controller.h>

bool CanReachActor(MobileActor* pActor, MobileActor* pTarget, float fDistance);   // 0x0053b830
float __cdecl GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);   // 0x0053ad70

// A negative duration is already over; zero never runs out.
bool AIPackage::IsDurationOver() {
    m_bDone = false;
    if (!m_bStarted) return false;
    float fDuration = m_usDuration;
    if (fDuration < 0.0f) return m_bDone = true;
    float fHour = g_pWorldController->m_pGvarGameHour->GetFloatValue();
    if (fDuration != 0.0f) {
        if (fHour - m_fStartGameHour >= fDuration) return m_bDone = true;
        if ((float)(m_iHourOfDay * 0.01) == fHour) m_bDone = true;
    }
    return m_bDone;
}

void AIPackageWander::Update() {
    if (IsRunning() && !m_bDone) {
        if (IsDurationOver() && m_bDone) return;
        if (!m_bMoving) ChooseDestination();
        if (m_bMoving) WalkToTarget();
    }
}

void AIPackageEscort::Update() {
    if (IsRunning() && !m_bDone) {
        if (IsDurationOver() && m_bDone) return;
        if (!m_bMoving) ChooseDestination();
        if (!m_bDone && m_bMoving) WalkToTarget();
    }
}

// Remembers where the followed actor went, one point every time it got 128
// units farther than the distance to keep.
void AIPackageFollow::Update() {
    if (IsRunning() && !m_bDone) {
        if (IsDurationOver() && m_bDone) return;
        if (!m_pTargetActor) {
            m_bDone = true;
        } else {
            WorldPoint kTarget;
            kTarget = *m_pTargetActor->GetReferencePosition();
            if (GetDistance(&m_kLastTargetPosition, &kTarget) > m_fDistance + 128.0f) {
                m_kLastTargetPosition = kTarget;
                m_kPoints.push_back(kTarget);
            }
        }
        ChooseDestination();
        if (!m_bDone) WalkToTarget();
    }
}

static inline void TakeNextPoint(AIPackageTravel* pPackage) {
    pPackage->m_kTargetPosition = GetFirstPoint(pPackage->m_pPath->m_kPoints);
    pPackage->m_pPath->m_kPoints.pop_front();
    pPackage->m_pOwningActor->m_kActionData.m_kWalkDestination = pPackage->m_kTargetPosition;
    pPackage->m_bMoving = true;
}

static inline bool IsMoving(AIPackageTravel* pPackage) { return pPackage->m_bMoving; }

void AIPackageTravel::Update() {
    if (IsRunning() && !m_bDone) {
        if (!IsMoving(this) && m_pPath->m_kPoints.size()) TakeNextPoint(this);
        if (!m_bDone && IsMoving(this)) WalkToTarget();
    }
}

void AIPackageActivate::Update() {
    if (IsRunning() && !m_bDone) {
        if (GetDistance(m_pOwningActor->GetReferencePosition(), &m_kTargetPosition) > 128.0f) {
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
        } else {
            m_pTargetReference->Activate(m_pOwningActor->m_pReference, 1);
        }
    }
}

bool AIPackageActivate::IsRunning() {
    if (m_bStarted || m_bDone) return true;
    m_bFinalized = false;
    if (m_pOwningActor && m_pOwningActor->IsActiveInline()) {
        m_pOwningActor->GetAnimationController()->StopTurning();
        if (m_pTargetReference) {
            Cell* pCell = m_pTargetReference->GetCell();
            MobileActor* pActor = m_pOwningActor;
            if (!pCell || pActor->GetCell() == pCell) {
                m_kTargetPosition = m_pTargetReference->m_kPosition;
                m_pOwningActor->m_kActionData.m_kWalkDestination = m_kTargetPosition;
                m_bStarted = true;
                return true;
            }
        }
        m_pOwningActor->StopMoving();
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
        m_bDone = true;
        m_bStarted = true;
        return true;
    }
    return false;
}

// Makes the two friends, and takes over the path kept from a save game. Each
// follower keeps 128 units further back than the one before it.
bool AIPackageFollow::IsRunning() {   // 0x005357f0
    if (m_bStarted || m_bDone) return true;
    m_bFinalized = false;
    if (!m_pOwningActor || !m_pOwningActor->IsActiveInline()) return false;
    if (!m_pTargetActor || !m_pTargetActor->IsActiveInline()) {
        m_bDone = true;
        return false;
    }
    if (!m_pOwningActor->GetFriendlyActorList()->Contains(m_pTargetActor)) m_pTargetActor->AddFriendlyActor(m_pOwningActor);
    bool bHasPath = false;
    std::list<WorldPoint>* pSavedPath = (std::list<WorldPoint>*)m_pOwningActor->m_pList3A0;
    if (pSavedPath) {
        m_kPoints = *pSavedPath;
        m_pOwningActor->SetList3A0(0);
        bHasPath = true;
    }
    m_fDistance = 0.0f;
    IteratedList* pFriends = m_pTargetActor->GetFriendlyActorList();
    unsigned short usCount = pFriends->GetCount();
    if (usCount > 2) {
        unsigned short i;
        for (i = 0; i < usCount; i++) {
            IteratedList::Node* pFriend = pFriends->GetAt(i);
            if (pFriend && pFriend->m_pData == m_pOwningActor) break;
        }
        m_fDistance = i * 128.0f;
    }
    if (!bHasPath && !CanReachActor(m_pOwningActor, m_pTargetActor, m_fDistance + 384.0f)) return m_bStarted;
    m_pOwningActor->GetAnimationController()->StopTurning();
    m_fStartGameHour = g_pWorldController->m_pGvarGameHour->GetFloatValue();
    m_pOwningActor->m_sGreetDuration = 0;
    m_kTargetPosition = *m_pTargetActor->GetReferencePosition();
    m_kLastTargetPosition = m_kTargetPosition;
    m_bMoving = true;
    m_bStarted = true;
    return true;
}

// The same as SetStartPosition, for the caller that inlines it.
static inline void SetStart(AIPackage* pPackage, NiPoint3* pPosition) {
    if (!pPackage->m_pStartPosition) pPackage->m_pStartPosition = new NiPoint3;
    if (pPosition->x == NiPoint3::ZERO.x && pPosition->y == NiPoint3::ZERO.y
        && pPosition->z == NiPoint3::ZERO.z) {
        pPosition->x = FLT_MAX;
    }
    CopyPoint(pPackage->m_pStartPosition, pPosition);
}

static inline void SetWalkDestination(MobileActor* pActor, const NiPoint3& kPoint) {
    if (pActor->m_kActionData.m_kWalkDestination.x != kPoint.x || pActor->m_kActionData.m_kWalkDestination.y != kPoint.y
        || pActor->m_kActionData.m_kWalkDestination.z != kPoint.z) {
        pActor->m_kActionData.m_kWalkDestination = kPoint;
    }
}

static inline bool CanWalk(MobileActor* pActor) {
    return ((Actor*)pActor->m_pReference->m_pBaseObject)->CanWalk();
}

// Remembers where the actor starts and in which cell. An actor that left that cell goes back
// first: straight there when it flies or swims, else by a path. With a distance to wander it
// gets a path over the cell's path grid.
bool AIPackageWander::IsRunning() {   // 0x00533750
    if (m_bStarted || m_bDone) return true;
    m_bFinalized = false;
    if (!m_pOwningActor || !m_pOwningActor->IsActiveInline()) return false;
    if (!m_bUnknown4F) {
        m_fStartGameHour = g_pWorldController->m_pGvarGameHour->GetFloatValue();
        NiPoint3* pHome = &m_pOwningActor->m_kActionData.m_kHomePosition;
        SetStart(this, pHome);
        Cell* pCell = m_pOwningActor->GetCell();
        if (pCell) {
            if (!pCell->IsInterior()) {
                m_pDestinationCell = g_pDataHandler->GetExteriorCell((int)m_pStartPosition->x >> 13, (int)m_pStartPosition->y >> 13);
            } else {
                m_pDestinationCell = pCell;
            }
        }
        m_pOwningActor->GetAnimationController()->StopTurning();
        m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_WAIT);
        m_bUnknown4F = true;
    }
    unsigned int uiDistance = m_iDistance;
    if (uiDistance == 0.0f) {
        m_pOwningActor->m_sGreetDuration = 0;
        m_fStartGameHour = g_pWorldController->m_pGvarGameHour->GetFloatValue();
    } else {
        Cell* pCell = m_pDestinationCell;
        MobileActor* pActor = m_pOwningActor;
        if (pCell && pActor->GetCell() != pCell) {
            if (m_pOwningActor->GetMovementBit(MOVEMENT_BIT_FLYING) || m_pOwningActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
                NiPoint3* pStart = m_pStartPosition;
                m_kTargetPosition = *(NiPoint3*)&GetPointOrOrigin(pStart);
                SetWalkDestination(m_pOwningActor, m_kTargetPosition);
                if (!m_pOwningActor->WalkTo(&m_kTargetPosition)) {
                    if (!m_pOwningActor->TurnTowards(&m_kTargetPosition, 15.0f, false)) return false;
                    m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
                    return false;
                }
            }
            if (m_pOwningActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_FLEE) {
                m_pPathGrid = m_pOwningActor->GetCell()->GetPathGrid();
                if (m_pPathGrid) m_pOwningActor->StartPathTo(m_pOwningActor->m_kActionData.m_kHomePosition);
            }
            if (m_pOwningActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_FLEE) {
                m_pOwningActor->ClearMovementFlags();
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                m_bStarted = true;
                m_bDone = true;
                return true;
            }
            return false;
        }
        if (m_iDistance && CanWalk(m_pOwningActor) && m_pDestinationCell) {
            m_pPathGrid = m_pDestinationCell->GetPathGrid();
            if (m_pPathGrid && m_pPathGrid->m_usNodeCount && !m_pPath) {
                m_sFailedPaths = 0;
                m_pPath = new AIPath;
                m_pPath->m_pActor = m_pOwningActor;
                m_pPath->m_pTarget = 0;
                m_pPath->Start(m_pPathGrid, m_pDestinationCell);
            }
        }
    }
    m_bStarted = true;
    return true;
}
