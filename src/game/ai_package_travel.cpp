// TES3::AIPackageTravel: starting the walk to a place.
#include <float.h>
#include <new>
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mobile_active.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/vector3.h>

bool CanSee(const NiPoint3* pFrom, float fFromHeight, const NiPoint3* pTo, float fToHeight);   // 0x0053b200

// The same as SetStartPosition, for the caller that inlines it.
static inline void SetStart(AIPackage* pPackage, NiPoint3* pPosition) {
    if (!pPackage->m_pStartPosition) pPackage->m_pStartPosition = new NiPoint3;
    if (pPosition->x == NiPoint3::ZERO.x && pPosition->y == NiPoint3::ZERO.y
        && pPosition->z == NiPoint3::ZERO.z) {
        pPosition->x = FLT_MAX;
    }
    CopyPoint(pPackage->m_pStartPosition, pPosition);
}

// Stops the actor and ends the package. The two last places write it out: calls after `new
// AIPath` would take inlining budget from its constructor.
static inline bool StopAndFinish(AIPackage* pPackage) {
    pPackage->m_pOwningActor->ClearMovementFlags();
    pPackage->m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
    pPackage->m_bStarted = true;
    pPackage->m_bDone = true;
    return true;
}

// Walks straight to the destination when the actor can see it. When something gets in the way,
// or it cannot be seen, finds a path over the cell's path grid. Ends when there is neither.
bool AIPackageTravel::IsRunning() {   // 0x00534330
    if (m_bStarted || m_bDone) return true;
    m_bFinalized = false;
    if (!m_pOwningActor || !m_pOwningActor->IsActiveInline()) return false;
    m_pOwningActor->m_sGreetDuration = 0;
    if (!m_bMoving) {
        m_pOwningActor->GetAnimationController()->StopTurning();
        m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_WAIT);
        m_pOwningActor->m_kActionData.m_kHomePosition = *m_pOwningActor->GetReferencePosition();
        SetStart(this, &m_pOwningActor->m_kActionData.m_kHomePosition);
        Cell* pOwnCell = m_pOwningActor->GetCell();
        if (pOwnCell) {
            if (!pOwnCell->IsInterior()) {
                m_pDestinationCell = g_pDataHandler->GetExteriorCell((int)m_pStartPosition->x >> 13, (int)m_pStartPosition->y >> 13);
            } else {
                m_pDestinationCell = pOwnCell;
            }
        }
        Cell* pCell = m_pDestinationCell;
        MobileActor* pActor = m_pOwningActor;
        if (pCell && pActor->GetCell() != pCell) return StopAndFinish(this);
        if (CanSee(m_pOwningActor->GetReferencePosition(), m_pOwningActor->GetHeight(), &m_kStayPoint, m_pOwningActor->GetHeight())) {
            m_bMoving = true;
            m_kTargetPosition = m_kStayPoint;
        }
    }
    if (m_bMoving) {
        if (!m_pOwningActor->TurnTowards(&m_kTargetPosition, 15.0f, false)) return false;
        if (WalkToTarget()) return StopAndFinish(this);
        if (!m_pOwningActor->m_cUnknown226 && !m_pOwningActor->m_sBlockingCollisions) {
            m_cUnknown04 = 1;
            m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_WALK;
            return false;
        }
        m_bMoving = false;
        m_pOwningActor->ClearMovementFlags();
        m_pOwningActor->m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_UNDECIDED);
    }
    m_cUnknown04 = 0;
    PathGrid* pGrid = m_pDestinationCell->GetPathGrid();
    if (pGrid && pGrid->m_usNodeCount) {
        if (!m_pPath) {
            m_pPath = new AIPath;
            m_pPath->m_pActor = m_pOwningActor;
            m_pPath->m_pTarget = 0;
            m_pPath->Start(pGrid, m_pDestinationCell);
        }
        if (m_pPath) {
            Vector3 kFrom;
            kFrom = *m_pOwningActor->GetReferencePosition();
            if (!m_pPath->FindPath((int)kFrom.x, (int)kFrom.y, (int)kFrom.z, (int)m_kStayPoint.x, (int)m_kStayPoint.y, (int)m_kStayPoint.z)) {
                m_pOwningActor->ClearMovementFlags();
                m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
                m_bStarted = true;
                m_bDone = true;
                return true;
            }
            m_cUnknown04 = 1;
            m_bMoving = false;
            m_bStarted = true;
        }
        return m_bStarted;
    }
    m_pOwningActor->ClearMovementFlags();
    m_pOwningActor->m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
    m_bStarted = true;
    m_bDone = true;
    return true;
}
