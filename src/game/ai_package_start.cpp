// TES3::AIPackage: starting a package that walks to a place.
#include <float.h>
#include <new>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/mobile_active.h>
#include <game/reference.h>
#include <game/world_controller.h>

bool CanReachActor(MobileActor* pActor, MobileActor* pTarget, float fDistance);   // 0x0053b830

// The same as SetStartPosition, for the callers that inline it.
static inline void SetStart(AIPackage* pPackage, NiPoint3* pPosition) {
    if (!pPackage->m_pStartPosition) pPackage->m_pStartPosition = new NiPoint3;
    if (pPosition->x == NiPoint3::ZERO.x && pPosition->y == NiPoint3::ZERO.y
        && pPosition->z == NiPoint3::ZERO.z) {
        pPosition->x = FLT_MAX;
    }
    *pPackage->m_pStartPosition = *pPosition;
}

static inline void SetGreetDuration(MobileActor* pActor, short sDuration) {
    pActor->m_sGreetDuration = sDuration;
}

// Makes the two friends and waits until the escorted actor is near. Walks over the cell's path
// grid when it has one, else straight to the destination.
bool AIPackageEscort::IsRunning() {   // 0x00534da0
    if (m_bStarted || m_bDone) return true;
    m_bFinalized = false;
    if (!m_pOwningActor || !m_pOwningActor->IsActiveInline()) return false;
    if (!m_pTargetActor || !m_pTargetActor->IsActiveInline()) return false;
    if (!m_pOwningActor->GetFriendlyActorList()->Contains(m_pTargetActor)) m_pTargetActor->AddFriendlyActor(m_pOwningActor);
    if (!CanReachActor(m_pOwningActor, m_pTargetActor, 384.0f)) return m_bStarted;
    SetGreetDuration(m_pOwningActor, 0);
    m_fStartGameHour = g_pWorldController->m_pGvarGameHour->GetFloatValue();
    if (!m_bMoving) {
        m_pOwningActor->GetAnimationController()->StopTurning();
        m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_WAIT);
        m_pOwningActor->m_kActionData.m_kHomePosition = *m_pOwningActor->GetReferencePosition();
        SetStart(this, &m_pOwningActor->m_kActionData.m_kHomePosition);
        Cell* pCell = m_pDestinationCell;
        MobileActor* pActor = m_pOwningActor;
        if (pCell && pActor->GetCell() != pCell) {
            m_pOwningActor->ClearMovementFlags();
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
            m_bStarted = true;
            m_bDone = true;
            return true;
        }
    }
    PathGrid* pGrid = m_pOwningActor->GetCell()->GetPathGrid();
    if (pGrid && pGrid->m_bIsLoaded && pGrid->m_usNodeCount) {
        if (!m_pPath) {
            m_pPath = new AIPath;
            m_pPath->SetActor(m_pOwningActor);
            m_pPath->SetTarget(0);
            if (!m_pDestinationCell) m_pDestinationCell = m_pOwningActor->GetCell();
            m_pPath->Start(pGrid, m_pDestinationCell);
        }
        if (m_pPath) {
            NiPoint3* pFrom = m_pOwningActor->GetReferencePosition();
            float fX = pFrom->x;
            float fY = pFrom->y;
            float fZ = pFrom->z;
            if (!m_pPath->FindPath((int)fX, (int)fY, (int)fZ, (int)m_kStayPoint.x, (int)m_kStayPoint.y, (int)m_kStayPoint.z)) {
                m_bDone = true;
            } else {
                m_cUnknown04 = 1;
                m_bMoving = false;
            }
            m_bStarted = true;
        }
    }
    if (!m_bDone && !m_cUnknown04) {
        m_bMoving = true;
        m_kTargetPosition = m_kStayPoint;
        m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
    }
    m_bStarted = true;
    return true;
}
