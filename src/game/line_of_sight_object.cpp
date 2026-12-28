// Whether one object of a cell is in the line of sight.
#include <game/ni_pick.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/reference_extra_data.h>
#include <game/world_bound.h>
#include <ni/NiNode.h>

extern NiPick g_kFloorPick;                        // 0x007cfbf0

// Actors, whatever can be picked up and markers never block the view. The rest
// does when it is near enough and the pick hits it, or its collision node when
// it has one, though that is hidden. Working name.
bool IsLineBlockedByObject(NiAVObject* pObject, const NiPoint3* pFrom, const NiPoint3* pLine, float fLength) {   // 0x0053af90
    if (!pObject) return false;
    ReferenceExtraData* pData = AsReferenceData(FIRST_EXTRA_DATA(pObject));
    if (!pData) return false;
    Reference* pReference = pData->m_pReference;
    if (!pReference || pReference->IsLocationMarker()) return false;
    switch (pReference->m_pBaseObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_ALCHEMY:
    case OBJECT_TYPE_APPARATUS:
    case OBJECT_TYPE_ARMOR:
    case OBJECT_TYPE_BOOK:
    case OBJECT_TYPE_CLOTHING:
    case OBJECT_TYPE_CREATURE:
    case OBJECT_TYPE_INGREDIENT:
    case OBJECT_TYPE_LEVELED_CREATURE:
    case OBJECT_TYPE_LOCKPICK:
    case OBJECT_TYPE_MISC_ITEM:
    case OBJECT_TYPE_NPC:
    case OBJECT_TYPE_PROBE:
    case OBJECT_TYPE_REPAIR_TOOL:
    case OBJECT_TYPE_SOUND:
    case OBJECT_TYPE_WEAPON:
        return false;
    case OBJECT_TYPE_LIGHT:
        if (pReference->m_pBaseObject->GetWeight() != 0.0f) return false;
        break;
    }
    NiAVObject* pCollision = pReference->m_spSceneCollisionRoot.m_pObject;
    const NiPoint3& kCenter = GetBound(pObject)->m_kCenter;
    NiPoint3 kDelta(pFrom->x - kCenter.x, pFrom->y - kCenter.y, pFrom->z - kCenter.z);
    float fRadius = GetBound(pObject)->m_fRadius;
    if (kDelta.y * kDelta.y + kDelta.x * kDelta.x + kDelta.z * kDelta.z - fRadius * fRadius > fLength * fLength) return false;
    if (pCollision) {
        g_kFloorPick.m_bObserveAppCullFlag = false;
        g_kFloorPick.m_spRoot = pCollision;
    } else {
        g_kFloorPick.m_bObserveAppCullFlag = true;
        g_kFloorPick.m_spRoot = pObject;
    }
    return g_kFloorPick.PickObjects(*pFrom, *pLine, false, fLength);
}
