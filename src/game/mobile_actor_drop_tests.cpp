// MobileActor: looks for ground under the corners of the actor's box.
#include <float.h>
#include <game/bounding_volume.h>
#include <game/collision_vector.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/ni_pick.h>
#include <game/node_transform.h>
#include <game/pointer_assign.h>
#include <game/reference.h>
#include <ni/NiClasses.h>
#include <ni/NiNode.h>

// The box of a mobile in the world. In a union it is the first volume.
static inline NiBoxBV* GetWorldBox(MobileObject* pMobile) {
    if (pMobile->GetActorBit(MOBILE_BIT_USES_UNION_BV)) {
        NiUnionBV* pUnion = (NiUnionBV*)((NodeCollision*)(NiNode*)pMobile->m_pReference->m_spSceneNode)->m_pWorldVolume;
        return (NiBoxBV*)(pUnion->m_uiSize > 0 ? pUnion->m_ppVolumes[0] : 0);
    }
    return (NiBoxBV*)((NodeCollision*)(NiNode*)pMobile->m_pReference->m_spSceneNode)->m_pWorldVolume;
}

// The vector operators here write to the result they are given, and return it.
static inline CollisionVector& SetSum(CollisionVector& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    const NiPoint3& kFrom = kA;
    kResult.Set(kFrom.x + kB.x, kFrom.y + kB.y, kFrom.z + kB.z);
    return kResult;
}

static inline CollisionVector& SetAlong(CollisionVector& kResult, const NiPoint3& kAxis, float fDistance) {
    CollisionVector& kTo = kResult;
    kTo.Set(kAxis.x * fDistance, kAxis.y * fDistance, kAxis.z * fDistance);
    return kResult;
}

static inline CollisionVector& SetBack(CollisionVector& kResult, const NiPoint3& kAxis, float fDistance) {
    fDistance = -fDistance;
    kResult.Set(kAxis.x * fDistance, kAxis.y * fDistance, kAxis.z * fDistance);
    return kResult;
}

static inline void MarkCorner(unsigned char* pucCorners, int iCorner) {
    switch (iCorner) {
    case 0: *pucCorners |= ACTOR_CORNER_FRONT_RIGHT; break;
    case 1: *pucCorners |= ACTOR_CORNER_FRONT_LEFT; break;
    case 2: *pucCorners |= ACTOR_CORNER_BACK_RIGHT; break;
    case 3: *pucCorners |= ACTOR_CORNER_BACK_LEFT; break;
    }
}

bool MobileActor::DropObjectRayTests(float fRise, NiNode* pCollider, float* pfHeight, NiPoint3* pNormal, unsigned char* pucCorners) {   // 0x00525ee0
    *pfHeight = -FLT_MAX;
    *pNormal = NiPoint3::ZERO;
    *pucCorners = 0;
    bool bFound = false;
    NiPoint3 kPosition;
    kPosition = m_pReference->m_kPosition;
    if (!pCollider) {
        g_pDataHandler->GetLandHeightAtPosition(&kPosition, pfHeight);
        g_pDataHandler->GetLandNormalAtPosition(&kPosition, pNormal);
        *pucCorners = ACTOR_CORNERS_MARK;
        return true;
    }
    NiBoxBV* pBox = GetWorldBox(this);
    CollisionVector akCorners[4];
    {
        CollisionVector kY, kX, kSide, kSum;
        const NiPoint3& kForward = SetAlong(kY, pBox->m_akAxes[1], pBox->m_afExtents[1]);
        akCorners[0] = SetSum(kSum, SetSum(kSide, kPosition, SetAlong(kX, pBox->m_akAxes[0], pBox->m_afExtents[0])), kForward);
    }
    {
        CollisionVector kY, kX, kSide, kSum;
        const NiPoint3& kForward = SetAlong(kY, pBox->m_akAxes[1], pBox->m_afExtents[1]);
        akCorners[1] = SetSum(kSum, SetSum(kSide, kPosition, SetBack(kX, pBox->m_akAxes[0], pBox->m_afExtents[0])), kForward);
    }
    {
        CollisionVector kY, kX, kSide, kSum;
        const NiPoint3& kForward = SetBack(kY, pBox->m_akAxes[1], pBox->m_afExtents[1]);
        akCorners[2] = SetSum(kSum, SetSum(kSide, kPosition, SetAlong(kX, pBox->m_akAxes[0], pBox->m_afExtents[0])), kForward);
    }
    {
        CollisionVector kY, kX, kSide, kSum;
        const NiPoint3& kForward = SetBack(kY, pBox->m_akAxes[1], pBox->m_afExtents[1]);
        akCorners[3] = SetSum(kSum, SetSum(kSide, kPosition, SetBack(kX, pBox->m_akAxes[0], pBox->m_afExtents[0])), kForward);
    }
    float fHighest = -FLT_MAX;
    NiPoint3 kHighestNormal;
    kHighestNormal = NiPoint3::ZERO;
    NiPoint3 kOrigin(0.0f, 0.0f, 0.0f);
    NiPoint3 kDown(0.0f, 0.0f, -1.0f);
    g_kMobPick.m_ePickType = NiPick::FIND_ALL;
    AssignPointer(g_kMobPick.m_spRoot, pCollider);
    for (int i = 0; i < 4; i++) {
        kOrigin = akCorners[i];
        kOrigin.z += fRise;
        if (g_kMobPick.PickObjects(kOrigin, kDown, false, 0.0f)) {
            for (unsigned int j = 0; j < g_kMobPick.m_kResults.m_uiSize; j++) {
                NiPickRecord* pHit = g_kMobPick.m_kResults.m_ppBase[j];
                if (!pHit) continue;
                NiNode* pParent = ((NodeTransform*)pHit->m_pObject)->GetParent();
                if (pParent && pParent->GetRTTI() == &AvoidNode::m_RTTI) continue;
                if (pHit->m_kIntersection.z > fHighest) {
                    fHighest = pHit->m_kIntersection.z;
                    kHighestNormal = pHit->m_kNormal;
                    bFound = true;
                }
                MarkCorner(pucCorners, i);
            }
        }
    }
    *pfHeight = fHighest;
    *pNormal = kHighestNormal;
    g_kMobPick.ClearResults();
    g_kMobPick.m_spRoot = 0;
    g_kMobPick.m_ePickType = NiPick::FIND_FIRST;
    return bFound;
}
