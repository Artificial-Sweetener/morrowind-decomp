// TES3::AIPackageWander: picking the point to wander to.
#include <new>
#include <game/ai_package.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/combat_session.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/util.h>
#include <game/vector3.h>

// A random point of the path grid, or the start when the actor has gone too far from it.
// Without a path the actor walks straight to a random point. After several failures to find
// a way the path is given up.
void AIPackageWander::ChooseWanderTarget() {   // 0x00533d00
    m_bMoving = false;
    NiPoint3 kPosition = *m_pOwningActor->GetReferencePosition();
    Vector3 kStart = GetPointOrOrigin(m_pStartPosition);
    if (m_pPath) {
        m_pPath->EraseLists();
        unsigned int uiDistance = m_iDistance;
        if (GetPointDistance((NiPoint3*)&kStart, &kPosition) >= uiDistance) {
            m_kStayPoint = *(NiPoint3*)&kStart;
        } else {
            IteratedList* pNodes = &m_pPathGrid->m_kNodes;
            IteratedList::Node* pNode = pNodes->GetAt((unsigned int)TES3_Rand(0) % pNodes->GetCount());
            m_kStayPoint = ((PathGridNode*)pNode->GetData())->GetPosition();
            if (!g_pDataHandler->m_pCurrentInteriorCell) {
                m_kStayPoint.x += m_pDestinationCell->GetExteriorGridX() << 13;
                m_kStayPoint.y += m_pDestinationCell->GetExteriorGridY() << 13;
            }
        }
        if (!m_pPath->FindPath((int)kPosition.x, (int)kPosition.y, (int)kPosition.z,
                               (int)m_kStayPoint.x, (int)m_kStayPoint.y, (int)m_kStayPoint.z)) {
            if (m_sFailedPaths++ > 5) {
                delete m_pPath;
                m_pPath = 0;
            }
        } else {
            m_sFailedPaths = 0;
            m_cUnknown04 = 1;
        }
    } else {
        m_cUnknown04 = 0;
        unsigned int uiDistance = m_iDistance;
        if (GetPointDistance((NiPoint3*)&kStart, &kPosition) >= uiDistance) {
            m_kStayPoint = *(NiPoint3*)&kStart;
        } else {
            ChooseRandomTarget();
            m_kStayPoint = m_kTargetPosition;
            m_bMoving = true;
        }
    }
}
