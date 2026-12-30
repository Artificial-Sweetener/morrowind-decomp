// AnimationData::HeadTracking: whether an actor turns its head to look at someone.
#include <math.h>
#include <game/animation_data.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/world_bound.h>
#include <game/world_controller.h>

enum { GMST_fMaxHeadTrackDistance = 0x3DB, GMST_fInteriorHeadTrackMult = 0x3DC };

// The two settings, read once.
extern float g_fMaxHeadTrackDistance;       // 0x007c8784
extern float g_fInteriorHeadTrackMult;      // 0x007c8788

struct LookVector : public NiPoint3 {
    LookVector() {}
    LookVector(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    void operator=(const NiPoint3& kPoint) { x = kPoint.x; y = kPoint.y; z = kPoint.z; }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    // Returns the old length; a zero vector when it is tiny.
    float Normalize() {
        float fLength = (float)GetLength();
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x *= fInverse;
            y *= fInverse;
            z *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
            fLength = 0.0f;
        }
        return fLength;
    }
};

static inline LookVector operator-(const NiPoint3& kA, const NiPoint3& kB) {
    return LookVector(kA.x - kB.x, kA.y - kB.y, kA.z - kB.z);
}

static inline void GetColumn(const NiMatrix3& kMatrix, int iColumn, NiPoint3& kColumn) {
    kColumn.x = kMatrix.m_pEntry[0][iColumn];
    kColumn.y = kMatrix.m_pEntry[1][iColumn];
    kColumn.z = kMatrix.m_pEntry[2][iColumn];
}

static inline float GetBoxTop(Reference* pReference) {
    NiPoint3 kMax;
    return pReference->GetBoundingBoxMax(&kMax)->z;
}

void AnimationData::HeadTracking(Reference* pReference, Reference* pTarget) {   // 0x0046f910
    if (pReference == pTarget) return;
    if (pReference->GetDisabled() || pTarget->GetDisabled()) return;
    if (g_fMaxHeadTrackDistance == 0.0f) {
        g_fMaxHeadTrackDistance = g_pWorldController->GetFloatGameSetting(GMST_fMaxHeadTrackDistance);
        g_fInteriorHeadTrackMult = g_pWorldController->GetFloatGameSetting(GMST_fInteriorHeadTrackMult);
    }

    // The larger the target against the actor, the farther it draws attention.
    float fRadius = GetBound(pReference->m_spSceneNode)->m_fRadius;
    float fTargetRadius = GetBound(pTarget->m_spSceneNode)->m_fRadius;
    LookVector kAway = pReference->m_kPosition - pTarget->m_kPosition;
    float fDistance = kAway.Normalize();
    if (g_pDataHandler->m_pCurrentInteriorCell && !g_pDataHandler->m_pCurrentInteriorCell->BehavesAsExterior()) {
        if (g_fInteriorHeadTrackMult * g_fMaxHeadTrackDistance * fTargetRadius / fRadius < fDistance
            || fDistance > m_fHeadLookClosestDistance) return;
    } else {
        if (g_fMaxHeadTrackDistance * fTargetRadius / fRadius < fDistance
            || fDistance > m_fHeadLookClosestDistance) return;
    }

    LookVector kForward;
    GetColumn(NODE_TRANSFORM(m_pActorNode)->GetLocalRotation(), 1, kForward);
    kForward.Normalize();
    float fSide = kForward.y * kAway.x - kForward.x * kAway.y;
    float fAhead = kForward.x * kAway.x + kForward.y * kAway.y;

    float fHeight = GetBoxTop(pReference);
    float fTargetHeight = GetBoxTop(pTarget);
    fHeight *= pReference->GetScale();
    fHeight *= pReference->m_pBaseObject->GetScale();
    fTargetHeight *= pTarget->GetScale();
    fTargetHeight *= pTarget->m_pBaseObject->GetScale();
    if (pReference->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
        PhysicalObject* pBase = pReference->m_pBaseObject;
        fHeight *= pBase->GetRace()->GetHeight(pBase->IsFemale());
    }
    if (pTarget->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
        PhysicalObject* pBase = pTarget->m_pBaseObject;
        fTargetHeight *= pBase->GetRace()->GetHeight(pBase->IsFemale());
    }

    LookVector kEyes;
    LookVector kTargetEyes;
    kEyes = pReference->m_kPosition;
    kTargetEyes = pTarget->m_kPosition;
    kEyes.z += fHeight;
    kTargetEyes.z += fTargetHeight;
    kEyes = kEyes - kTargetEyes;
    kEyes.Normalize();

    if (fAhead > 0.0f) return;   // behind the actor
    if (fabs(fSide) > 0.7f && fabs(kEyes.z) > 0.9f) return;
    if (fabs(fSide) <= 0.6f) m_kHeadLookTargetAngle.x = -fSide;
    else if (fSide > 0.0f) m_kHeadLookTargetAngle.x = -0.6f;
    else m_kHeadLookTargetAngle.x = 0.6f;
    if (fabs(kEyes.z) <= 0.8f) m_kHeadLookTargetAngle.y = -kEyes.z;
    else if (kEyes.z > 0.0f) m_kHeadLookTargetAngle.y = -0.8f;
    else m_kHeadLookTargetAngle.y = 0.8f;
    m_fHeadLookClosestDistance = fDistance;
}
