// MobileActor::CanFlyAt.
#include <float.h>
#include <math.h>
#include <game/ai_position.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/mobile_actor_inline.h>
#include <game/reference.h>
#include <game/unit_vector.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

static inline UnitVector Unitize(const NiPoint3& kVector) {
    UnitVector kResult;
    float fLength = (float)sqrt(kVector.y * kVector.y + kVector.x * kVector.x + kVector.z * kVector.z);
    if (fLength > 1e-06f) {
        float fInverse = 1.0f / fLength;
        kResult.x = kVector.x * fInverse;
        kResult.y = kVector.y * fInverse;
        kResult.z = kVector.z * fInverse;
    } else {
        kResult.x = 0.0f;
        kResult.y = 0.0f;
        kResult.z = 0.0f;
    }
    return kResult;
}

// The getters matter: with the fields themselves VC6 multiplies y the other way round.
static inline NiPoint3 Scale(const UnitVector& kVector, float fFactor) {
    float fScale = fFactor;
    return NiPoint3(kVector.GetX() * fScale, kVector.GetY() * fScale, kVector.GetZ() * fScale);
}

static inline NiPoint3 Add(const NiPoint3& kFirst, const NiPoint3& kSecond) {
    return NiPoint3(kFirst.x + kSecond.x, kFirst.y + kSecond.y, kFirst.z + kSecond.z);
}

// Outdoors, above the ground and below twice the height of the land in the
// cell, which counts as 2048 at least; indoors, out of the water. The point is
// first moved half the actor's length further, but away from the origin of the
// world rather than from the actor.
bool MobileActor::CanFlyAt(const NiPoint3* pPoint) {   // 0x005289d0
    float fLandHeight = 0.0f;
    NiPoint3 kPoint;
    kPoint = *pPoint;
    bool bResult = false;
    Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
    if (!pInterior) {
        UnitVector kDirection = Unitize(kPoint);
        float fHalfDepth = GetModelDepth(this) * 0.5f;
        kPoint = Add(Scale(kDirection, fHalfDepth), kPoint);
        g_pDataHandler->GetLandHeightAtPosition(&kPoint, &fLandHeight);
        float fHighest = FindCell(this)->GetOrCreateLandscape()->GetHeightRange().m_fMax;
        if (fLandHeight > fHighest) fHighest = fLandHeight;
        if (fHighest < 2048.0f) fHighest = 2048.0f;
        if (kPoint.z > 0.0f && fHighest + fHighest > kPoint.z) return true;
        if (kPoint.z > fLandHeight && kPoint.z > 0.0f && fHighest + fHighest > kPoint.z) bResult = true;
    } else {
        float fWaterLevel = (pInterior->m_uiCellFlags & 2) ? GetCurrentWaterLevel() : -FLT_MAX;
        if (kPoint.z > m_fHeight * 0.5f + fWaterLevel && kPoint.z < FLT_MAX) bResult = true;
    }
    return bResult;
}
