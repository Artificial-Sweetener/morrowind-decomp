// Test the camera path against the scene and the landscape.
#include <math.h>
#include <game/actor_animation_controller.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/ni_pick.h>
#include <game/point_argument.h>
#include <game/pointer_assign.h>
#include <game/reference.h>
#include <game/unit_vector.h>
#include <game/vector3.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

class ReferenceSceneNode;
Reference* __cdecl GetNodeReference(ReferenceSceneNode* pNode);   // 0x004c3c40

struct CameraOrbit {
    float ClipOffset(PointArgument kOrigin, NiPoint3* pOffset);   // 0x005434f0
};

struct CameraVector : public UnitVector {
    // Grouping x and z first preserves the order of the x87 products.
    double GetCameraLength() const { return sqrt((x * x + z * z) + y * y); }

    // A negligible offset has no direction.
    void Normalize() {
        float fLength = (float)GetCameraLength();
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x = GetX() * fInverse;
            y = GetY() * fInverse;
            z = GetZ() * fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
};

static inline float OffsetLength(const NiPoint3& kPoint) {
    return (float)sqrt(kPoint.x * kPoint.x + kPoint.y * kPoint.y + kPoint.z * kPoint.z);
}

static inline NiPoint3 ToOrigin(const NiPoint3& kOrigin, const NiPoint3& kHit) {
    NiPoint3 kDelta;
    kDelta.x = kOrigin.x - kHit.x;
    kDelta.y = kOrigin.y - kHit.y;
    kDelta.z = kOrigin.z - kHit.z;
    return kDelta;
}

float CameraOrbit::ClipOffset(PointArgument kOrigin, NiPoint3* pOffset) {
    PlayerAnimationController* pController = (PlayerAnimationController*)this;
    float fScale = 1.0f;
    float fDistance = OffsetLength(*pOffset);
    bool bBlocked = false;
    AssignPointer(pController->m_pPickData->m_spRoot, g_pDataHandler->m_pWorldObjectRoot);

    // Hide the player only while testing the visible world geometry.
    NiNode* pPlayerNode = g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneGraphNode();
    bool bCulled = pPlayerNode->GetAppCulled();
    pPlayerNode->SetAppCulled(true);
    pController->m_pPickData->m_ePickType = NiPick::FIND_ALL;
    if (pController->m_pPickData->PickObjects(kOrigin, *pOffset, false, fDistance)) {
        NiPickResults* pResults = &pController->m_pPickData->m_kResults;
        for (unsigned int i = 0; i < pResults->m_uiSize; ++i) {
            NiPickRecord* pHit = pResults->m_ppBase[i];
            if (!pHit || pHit->m_fDistance <= 0.0f || pHit->m_fDistance >= 1.0f) continue;
            ReferenceSceneNode* pNode = (ReferenceSceneNode*)pHit->m_pObject;
            Reference* pRef = GetNodeReference(pNode);
            if (pRef && (!pRef->GetBlocked() || pRef->GetNoCollision())) {
                fScale = pHit->m_fDistance;
                bBlocked = true;
                break;
            }
        }
    }
    g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneGraphNode()->SetAppCulled(bCulled);

    // This root supplies the collision geometry. Take only a closer hit.
    AssignPointer(pController->m_pPickData->m_spRoot, g_pDataHandler->m_pWorldPickObjectRoot);
    if (pController->m_pPickData->PickObjects(kOrigin, *pOffset, false, fDistance)) {
        NiPickResults* pResults = &pController->m_pPickData->m_kResults;
        for (unsigned int i = 0; i < pResults->m_uiSize; ++i) {
            NiPickRecord* pHit = pResults->m_ppBase[i];
            if (!pHit || pHit->m_fDistance <= 0.0f || pHit->m_fDistance >= fScale) continue;
            ReferenceSceneNode* pNode = (ReferenceSceneNode*)pHit->m_pObject;
            Reference* pRef = GetNodeReference(pNode);
            if (!pRef->GetBlocked() || pRef->GetNoCollision()) {
                fScale = pHit->m_fDistance;
                bBlocked = true;
                break;
            }
        }
    }

    NiPoint3 kEnd;
    kEnd.x = kOrigin.x + pOffset->x;
    kEnd.y = kOrigin.y + pOffset->y;
    kEnd.z = kOrigin.z + pOffset->z;
    NiPoint3 kHit;
    if (!g_pDataHandler->m_pCurrentInteriorCell &&
        g_pDataHandler->IsLineBlockedByLand((const Vector3*)&kOrigin, (const Vector3*)&kEnd, (Vector3*)&kHit, 8.0f)) {
        bBlocked = true;
        kEnd = ToOrigin(kOrigin, kHit);
        fScale = OffsetLength(kEnd) / fDistance;
    }

    if (fScale != 1.0f) {
        if (fScale < 0.1f) fScale = 0.1f;
        pOffset->x *= fScale;
        pOffset->y *= fScale;
        pOffset->z *= fScale;
    }
    if (bBlocked) {
        // Leave three units between the camera and the obstruction.
        CameraVector kClearance;
        kClearance.x = pOffset->x;
        kClearance.y = pOffset->y;
        kClearance.z = pOffset->z;
        kClearance.Normalize();
        kClearance.x *= 3.0f;
        kClearance.y *= 3.0f;
        kClearance.z *= 3.0f;
        pOffset->x -= kClearance.x;
        pOffset->y -= kClearance.y;
        pOffset->z -= kClearance.z;
    }
    pController->m_pPickData->ClearResults();
    pController->m_pPickData->m_spRoot = 0;
    pController->m_pPickData->m_ePickType = NiPick::FIND_FIRST;
    return fScale;
}
