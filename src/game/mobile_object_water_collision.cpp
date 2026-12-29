// MobileObject: running into land and water.
#include <math.h>
#include <game/bounding_volume.h>
#include <game/cell.h>
#include <game/collision_vector.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/node_velocity.h>
#include <game/point3.h>
#include <game/point_argument.h>
#include <game/pointer_assign.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/vector3.h>
#include <game/water_controller.h>
#include <ni/NiNode.h>

#define CELL_FLAG_HAS_WATER 2

extern const float g_fWaterStep;   // 0x007b1e14: 8. Working name.

// As Vector3::GetLength, with the sum in another order. Working name.
static inline float GetPointLength(const NiPoint3& kPoint) {
    return (float)sqrt(kPoint.z * kPoint.z + kPoint.y * kPoint.y + kPoint.x * kPoint.x);
}

static inline float GetDistance(const NiPoint3& kOffset) { return (float)((const Vector3&)kOffset).GetLength(); }

static inline void Unitize(NiPoint3& kPoint) {
    float fLength = kPoint.Length();
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        kPoint.x *= fInverse;
        kPoint.y *= fInverse;
        kPoint.z *= fInverse;
    } else {
        kPoint.x = 0.0f;
        kPoint.y = 0.0f;
        kPoint.z = 0.0f;
    }
}

static inline void Scale(NiPoint3& kPoint, float fScale) {
    kPoint.x *= fScale;
    kPoint.y *= fScale;
    kPoint.z *= fScale;
}

// The terrain pass reads each component through a getter. This keeps the
// x87 operand order for Y and Z in both multiplies.
static inline void ScaleStep(NiPoint3& kPoint, float fScale) {
    kPoint.x = ((CollisionVector&)kPoint).GetX() * fScale;
    kPoint.y = ((CollisionVector&)kPoint).GetY() * fScale;
    kPoint.z = ((CollisionVector&)kPoint).GetZ() * fScale;
}

static inline void NormalizeStep(NiPoint3& kPoint) {
    float fLength = kPoint.Length();
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        kPoint.x = ((CollisionVector&)kPoint).GetX() * fInverse;
        kPoint.y = ((CollisionVector&)kPoint).GetY() * fInverse;
        kPoint.z = ((CollisionVector&)kPoint).GetZ() * fInverse;
    } else {
        kPoint.x = 0.0f;
        kPoint.y = 0.0f;
        kPoint.z = 0.0f;
    }
}

static inline float GetExtent(NiBoxBV* pBox, int i) { return pBox->m_afExtents[i]; }
static inline const CollisionVector& GetAxis(NiBoxBV* pBox, int i) { return *(const CollisionVector*)&pBox->m_akAxes[i]; }

static inline void Offset(Point3& kResult, const NiPoint3& kAxis, float fDistance) {
    kResult.Set(kAxis.x * fDistance, kAxis.y * fDistance, kAxis.z * fDistance);
}

static inline Point3& Sum(Point3& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    kResult.Set(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
    return kResult;
}

static inline void ClearRoot(NiPointer<NiNode>& spRoot) { spRoot = (NiNode*)0; }

static inline void Advance(NiPoint3& kPoint, const NiPoint3& kStep) {
    kPoint.x += kStep.x;
    kPoint.y += kStep.y;
    kPoint.z += kStep.z;
}

void MobileObject::CollideWithTerrain(float fDeltaTime) {   // 0x00560150
    Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
    if (pInterior) return;
    NiNode* pNode = m_pReference->m_spSceneNode;
    Point3 kStart;
    kStart = m_pReference->m_kPosition;
    Point3 kEnd;
    {
        const NiPoint3& kVelocity = GetNodeVelocity(pNode);
        Point3 kWay(kVelocity.x * fDeltaTime, kVelocity.y * fDeltaTime, kVelocity.z * fDeltaTime);
        kEnd.Set(kStart.x + kWay.x, kWay.y + kStart.y, kWay.z + kStart.z);
    }
    CollisionVector kStep(kEnd.x - kStart.x, kEnd.y - kStart.y, kEnd.z - kStart.z);
    Point3 kPosition;
    kPosition = kStart;
    float fLength = (float)sqrt(kStep.y * kStep.y + kStep.z * kStep.z + kStep.x * kStep.x);
    int iSteps = FloatToInt((float)floor(fLength / g_fWaterStep)) + 2;
    NormalizeStep(kStep);
    ScaleStep(kStep, g_fWaterStep);

    // Terrain uses the first volume of a union. GetBoxBV uses the second.
    NiBoxBV* pBox;
    if (GetActorBit(MOBILE_BIT_USES_UNION_BV)) {
        NiUnionBV* pUnion = (NiUnionBV*)((NodeCollision*)(NiNode*)m_pReference->m_spSceneNode)->m_pModelVolume;
        pBox = (NiBoxBV*)pUnion->GetAt(0);
    } else {
        pBox = (NiBoxBV*)((NodeCollision*)(NiNode*)m_pReference->m_spSceneNode)->m_pModelVolume;
    }

    // Walk the four corners of the footprint and its centre. Separate scopes
    // let VC6 reuse the same four point temporaries at each corner.
    Point3 akPoints[5];
    {
        Point3 kY, kX, kSide, kSum;
        Offset(kY, pBox->m_akAxes[1], GetExtent(pBox, 1));
        Offset(kX, pBox->m_akAxes[0], GetExtent(pBox, 0));
        Sum(kSide, kStart, kX);
        akPoints[0] = Sum(kSum, kSide, kY);
    }
    {
        Point3 kY, kX, kSide, kSum;
        Offset(kY, pBox->m_akAxes[1], -GetExtent(pBox, 1));
        Offset(kX, pBox->m_akAxes[0], GetExtent(pBox, 0));
        Sum(kSide, kStart, kX);
        akPoints[1] = Sum(kSum, kSide, kY);
    }
    {
        Point3 kY, kX, kSide, kSum;
        Offset(kY, pBox->m_akAxes[1], GetExtent(pBox, 1));
        Offset(kX, pBox->m_akAxes[0], -GetExtent(pBox, 0));
        Sum(kSide, kStart, kX);
        akPoints[2] = Sum(kSum, kSide, kY);
    }
    {
        Point3 kY, kX, kSide, kSum;
        Offset(kY, pBox->m_akAxes[1], -GetExtent(pBox, 1));
        Offset(kX, pBox->m_akAxes[0], -GetExtent(pBox, 0));
        Sum(kSide, kStart, kX);
        akPoints[3] = Sum(kSum, kSide, kY);
    }
    akPoints[4] = kStart;

    for (int i = 0; i < iSteps; i++) {
        for (int j = 0; j < 5; j++) {
            Point3& kPoint = akPoints[j];
            float fLand;
            g_pDataHandler->GetLandHeightAtPosition(&kPoint, &fLand);
            if (fLand >= kPoint.z) {
                Collision kCollision;
                kCollision.m_bValid = true;
                kCollision.m_ucCollisionType = COLLISION_TYPE_TERRAIN;
                kCollision.m_pColliderRef = 0;
                if (fLength > 0.0f) {
                    float fTravel;
                    if (!i || iSteps == 2) fTravel = 0.0f;
                    else if (i == iSteps - 1) fTravel = fLength;
                    else {
                        // Time intermediate contacts halfway back along the step.
                        Point3 kHalf(kStep.x * 0.5f, kStep.y * 0.5f, kStep.z * 0.5f);
                        Point3 kDistance(kPosition.x - kStart.x, kPosition.y - kStart.y, kPosition.z - kStart.z);
                        Point3 kMid(kDistance.x - kHalf.x, kDistance.y - kHalf.y, kDistance.z - kHalf.z);
                        fTravel = (float)sqrt(kMid.x * kMid.x + kMid.y * kMid.y + kMid.z * kMid.z);
                    }
                    kCollision.m_fTime = fTravel / fLength * fDeltaTime;
                    if (kCollision.m_fTime < 0.0f) kCollision.m_fTime = 0.0f;
                } else kCollision.m_fTime = 0.0f;
                kCollision.m_kPoint = kPoint;
                Point3 kPrevious(kPosition.x - kStep.x, kPosition.y - kStep.y, kPosition.z - kStep.z);
                kCollision.m_kObjectPosition = kPrevious;
                kCollision.m_kVelocity = GetNodeVelocity(pNode);
                NiPoint3 kNormal;
                g_pDataHandler->GetLandNormalAtPosition(&kPoint, &kNormal);
                kCollision.m_kNormal.Pack(kNormal);
                ClearRoot(kCollision.m_spColliderRoot);
                HandleCollision(&kCollision);
            }
            Advance(kPoint, kStep);
        }
        Advance(kPosition, kStep);

        // Place the last set of samples exactly at the end of the movement.
        // Here the point operators and assignment are out of line.
        if (i == iSteps - 2) {
            kPosition = kEnd;
            kStep.Unitize();
            const CollisionVector& kAxisX = GetAxis(pBox, 0);
            const CollisionVector& kAxisY = GetAxis(pBox, 1);
            Point3 kLast(kStep.x * fLength, kStep.y * fLength, kStep.z * fLength);
            (PointArgument&)akPoints[0] = kStart + kAxisX * GetExtent(pBox, 0) + kAxisY * GetExtent(pBox, 1) + kLast;
            (PointArgument&)akPoints[1] = kStart + kAxisX * GetExtent(pBox, 0) + kAxisY * -GetExtent(pBox, 1) + kStep * fLength;
            (PointArgument&)akPoints[2] = kStart + kAxisX * -GetExtent(pBox, 0) + kAxisY * GetExtent(pBox, 1) + kStep * fLength;
            (PointArgument&)akPoints[3] = kStart + kAxisX * -GetExtent(pBox, 0) + kAxisY * -GetExtent(pBox, 1) + kStep * fLength;
            (PointArgument&)akPoints[4] = kStart + kStep * fLength;
        }
    }
}

// Walks along the way of the next step, and collides wherever that is under water.
void MobileObject::CollideWithWater(float fDeltaTime) {   // 0x00560be0
    if (!(g_pDataHandler->GetCurrentCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER)) return;
    float fWaterLevel = GetCurrentWaterLevel();
    NiNode* pNode = m_pReference->m_spSceneNode;
    Point3 kStart;
    kStart = m_pReference->m_kPosition;
    Point3 kEnd;
    {
        const NiPoint3& kVelocity = GetNodeVelocity(pNode);
        Point3 kWay(kVelocity.x * fDeltaTime, kVelocity.y * fDeltaTime, kVelocity.z * fDeltaTime);
        kEnd.Set(kStart.x + kWay.x, kWay.y + kStart.y, kWay.z + kStart.z);
    }
    Point3 kStep(kEnd.x - kStart.x, kEnd.y - kStart.y, kEnd.z - kStart.z);
    Point3 kPosition;
    kPosition = kStart;
    float fLength = GetPointLength(kStep);
    int iSteps = FloatToInt(fLength / g_fWaterStep) + 2;
    Unitize(kStep);
    Scale(kStep, g_fWaterStep);
    for (int i = 0; i < iSteps; i++) {
        if (fWaterLevel >= kPosition.z) {
            Collision kCollision;
            kCollision.m_bValid = true;
            kCollision.m_ucCollisionType = COLLISION_TYPE_WATER;
            kCollision.m_pColliderRef = 0;
            Point3 kLeft(kEnd.x - kPosition.x, kEnd.y - kPosition.y, kEnd.z - kPosition.z);
            kCollision.m_fTime = GetDistance(kLeft) / fLength * fDeltaTime;
            if (kCollision.m_fTime < 0.0f) kCollision.m_fTime = 0.0f;
            kCollision.m_kPoint = kPosition;
            kCollision.m_kObjectPosition = kPosition;
            kCollision.m_kVelocity = GetNodeVelocity(pNode);
            Vector3 kNormal;   // facing the object
            kCollision.SetNormal(*(NiPoint3*)((Vector3&)kStep).Negate(&kNormal));
            AssignPointer(kCollision.m_spColliderRoot, 0);
            HandleCollision(&kCollision);
        }
        (Vector3&)kPosition += (Vector3&)kStep;
        if (i == iSteps - 2) CopyPoint(&kPosition, &kEnd);
    }
}
