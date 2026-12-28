// CollisionResolver: finding the ground under an actor, and putting an actor that
// is off it, or in it, back on it.
#include <float.h>
#include <math.h>
#include <game/ai_behavior.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/iterated_list.h>
#include <game/magic.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/unit_vector.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

extern float g_fStepHeight;       // 0x007b1e1c: 32. Working name, after the message in ClampWalking
extern float g_fMaxClampDrop;     // 0x007b1e18: 64. Working name
extern const NiPoint3 g_kVfxUpAxis;   // 0x007de6c0

#define CELL_FLAG_HAS_WATER 2
// Kept between the feet and the ground.
#define GROUND_GAP 2.0f
// FindGround looks at the references whose bounds come this near to the actor,
// seen from above (the square of 50), and at no more than this many.
#define NEARBY_DISTANCE_SQUARED 2500.0f
#define MAX_NEARBY_REFERENCES 1000

// Whether an actor can stand on a slope with this normal, or slides down.
bool IsWalkableSlope(const NiPoint3* pNormal) {   // 0x005539b0
    UnitVector kNormal(*pNormal);
    float fLength = kNormal.Unitize();
    if (fLength == 0.0f) return true;
    float fMaxClimbable = g_pWorldController->m_pMobManager->m_fDotProductOfMaxClimbableSlope;
    return kNormal.Dot(g_kVfxUpAxis) > fMaxClimbable;
}

static inline const NiPoint3* GetNodeLocalVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? (NiPoint3*)pNode->m_pkVelocities : &NiPoint3::ZERO;
}

static inline float GetHeight(MobileActor* pActor) { return (float)(pActor->m_usHeightRescaled * 0.03125f); }
static inline bool IsMoved(MobileActor* pActor) { return pActor->GetActorBit(3) || pActor->m_ucCountCollisionResults; }

static inline const NiPoint3* GetNodeWorldVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? (NiPoint3*)pNode->m_pkVelocities + 1 : &NiPoint3::ZERO;
}

static inline bool IsWaterWalking(MobileActor* pActor) {
    return pActor->GetCell() && pActor->m_aiEffectAttributes[EFFECT_ATTRIBUTE_WATER_WALKING] > 0 &&
        (pActor->GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER);
}

// Just under the surface, where one that walks on water stands.
static inline float GetWaterSurface(MobileActor* pActor) { return pActor->GetCell()->GetWaterLevel() - 2.5f; }

// Which way the corners with ground under them lie, in the actor's own axes: x to
// the right, y forwards. False for any other combination.
static inline bool GetFreeDirection(unsigned char ucCorners, UnitVector& kFree) {
    switch (ucCorners) {
    case ACTOR_CORNER_BACK_LEFT | ACTOR_CORNER_BACK_RIGHT:
        kFree.x = 0.0f; kFree.y = -1.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_FRONT_LEFT | ACTOR_CORNER_FRONT_RIGHT:
    case ACTOR_CORNERS_MARK:
        kFree.x = 0.0f; kFree.y = 1.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_BACK_RIGHT | ACTOR_CORNER_FRONT_RIGHT:
        kFree.x = 1.0f; kFree.y = 0.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_BACK_LEFT | ACTOR_CORNER_FRONT_LEFT:
        kFree.x = -1.0f; kFree.y = 0.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_BACK_LEFT:
        kFree.x = -1.0f; kFree.y = -1.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_BACK_RIGHT:
        kFree.x = 1.0f; kFree.y = -1.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_FRONT_LEFT:
        kFree.x = -1.0f; kFree.y = 1.0f; kFree.z = 0.0f;
        break;
    case ACTOR_CORNER_FRONT_RIGHT:
        kFree.x = 1.0f; kFree.y = 1.0f; kFree.z = 0.0f;
        break;
    default:
        return false;
    }
    return true;
}

// The model's size along its own axes.
static inline float GetWidth(Reference* pReference) {
    NiPoint3 kMax;
    NiPoint3 kMin;
    return pReference->GetBoundingBoxMax(&kMax)->x - pReference->GetBoundingBoxMin(&kMin)->x;
}
static inline float GetDepth(Reference* pReference) {
    NiPoint3 kMin;
    NiPoint3 kMax;
    return pReference->GetBoundingBoxMax(&kMax)->y - pReference->GetBoundingBoxMin(&kMin)->y;
}
// Keeps an actor that walks on the ground: up steps, down small drops, and off
// slopes that are too steep. A bigger drop starts a fall.
// The message about the step height gives a string to its %2f, as in the original.
// NOT MATCHING YET (0x00552290): the original calls the three functions that
// IsWalkableSlope uses here (0x0040a7e0, Vector3::Normalize, 0x00438880), where
// ours expands them. With those as calls the size is right, and what differs is
// inside the two inlined Unitize calls: the original adds up the squares, and
// multiplies x, in another order. A Unitize with (x * x) + y * y + z * z that
// copies x to a local leaves 2 bytes, x in the second call, but does not fit the
// other functions here; about 600 variants tried.
void CollisionResolver::ClampWalking(MobileActor* pActor, bool bAnyHeight) {   // 0x00552290
    pActor->m_uiActorFlags &= ~MOBILE_FLAG_GROUND_COLLISION;
    pActor->m_pCollidingReference = 0;
    if (!bAnyHeight && !IsMoved(pActor)) return;

    NiPoint3 kNormal(0.0f, 0.0f, 1.0f);
    float fHeight = -FLT_MAX;
    float fMiddleHeight = -FLT_MAX;
    Reference* pGround = 0;
    unsigned char ucCorners = 0;
    bool bFound = FindGround(pActor, g_fStepHeight, &pGround, &fHeight, &fMiddleHeight, &kNormal, &ucCorners);
    bool bClamp = false;
    bool bFalls = false;
    bool bTooSteep = !IsWalkableSlope(&kNormal);
    float fFeet = pActor->m_pReference->m_kPosition.z;
    float fWaterLevel = pActor->GetCell()->GetWaterLevel();
    if (IsWaterWalking(pActor) && fHeight < fWaterLevel) {
        fHeight = GetWaterSurface(pActor);
        pGround = 0;
        fMiddleHeight = fHeight;
    }
    if (bFound) {
        if (fFeet >= fHeight) {
            if (fFeet - fHeight < g_fMaxClampDrop) {
                bClamp = true;
            } else {
                bFalls = true;
            }
        } else if (!bTooSteep) {
            if (fHeight - fFeet > g_fStepHeight * 2.0f) {
                DebugTrace("clampwalking : %2f : ignoring clamp for object over 2*stepheight above actor's footpoint",
                    pActor->m_pReference->m_pBaseObject->GetObjectID());
            }
            if (fHeight - fFeet < g_fStepHeight * 2.0f) bClamp = true;
        }
    }
    if (IsWaterWalking(pActor) && pActor->m_pReference->m_kPosition.z <= fWaterLevel) {
        fHeight = GetWaterSurface(pActor);
        pGround = 0;
        bClamp = true;
        fMiddleHeight = fHeight;
        bFalls = false;
    }
    if (bAnyHeight) {
        bFalls = false;
        fHeight = fMiddleHeight;
    }
    if (bAnyHeight || bClamp) {
        if (fHeight == -FLT_MAX) {
            if (!g_pDataHandler->m_bUnknownB4DD || pActor != g_pWorldController->GetMobilePlayer()) {
                Cell* pCell = g_pDataHandler->GetCurrentCell();
                const char* pcActor = pActor->m_pReference->m_pBaseObject->GetObjectID();
                DebugTrace("Attempt to force a clamp on \"%s\" in \"%s\" to nothing! Setting objHeight to %.2f.",
                    pcActor, pCell->GetObjectID(), fFeet);
            }
            fHeight = fFeet;
        }
        pActor->m_uiActorFlags |= MOBILE_FLAG_GROUND_COLLISION;
        pActor->m_pCollidingReference = pGround;
        fFeet = fHeight + GROUND_GAP;
        if (pActor->GetActorBit(22)) {
            if (bTooSteep) {
                if (!pActor->GetMovementBit(MOVEMENT_BIT_SLIDING)) pActor->SetSlopeSliding(true);
            } else {
                if (pActor->GetMovementBit(MOVEMENT_BIT_SLIDING)) pActor->SetSlopeSliding(false);
            }
        }
        float fWidth = GetWidth(pActor->m_pReference);
        float fDepth = GetDepth(pActor->m_pReference);
        float fSize = fDepth < fWidth ? fWidth : fDepth;
        float fMaxDrop = g_fMaxClampDrop;
        if (fSize > fMaxDrop) fMaxDrop = fSize;
        if (fMiddleHeight != -FLT_MAX && fFeet - fMiddleHeight > fMaxDrop && !pActor->GetMovementBit(MOVEMENT_BIT_FALLING) && pGround && !bAnyHeight) {
            // The middle hangs over a drop. The player, one that flees and one on
            // its way somewhere are pushed over the edge; the others step back.
            bool bPush = false;
            if (pActor->m_cActorType == ACTOR_TYPE_PLAYER || pActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_FLEE) {
                bPush = true;
            } else if (!pActor->GetActorBit(16) || !pActor->GetActorBit(20)) {
                AIPackage* pPackage = pActor->m_pAIPlanner->GetActivePackage();
                if (pPackage && !pPackage->m_bDone && (pPackage->m_cUnknown04 || pPackage->m_iPackageType == AI_PACKAGE_FOLLOW) &&
                    pPackage->m_iPackageType != AI_PACKAGE_WANDER) {
                    bPush = true;
                }
            }
            if (bPush) {
                pActor->m_uiActorFlags |= MOBILE_FLAG_PUSHED_ASIDE;
            } else {
                UnitVector kVelocity;
                kVelocity = *GetNodeWorldVelocity(pActor->m_pReference->m_spSceneNode);
                pActor->StepBack();
                if (pActor->m_kCollision1D4.m_bValid) return;
                // As if there were a wall over the drop.
                unsigned char ucFree = pActor->m_ucFreeCorners;
                if (ucFree > ACTOR_CORNERS_MARK) ucFree -= ACTOR_CORNERS_MARK;
                if (!GetFreeDirection(ucFree, kVelocity)) return;
                kVelocity.Unitize();
                Reference* pReference = pActor->m_pReference;
                kVelocity = pReference->GetRotationMatrix(false) * kVelocity;
                if (kVelocity == NiPoint3::ZERO) return;
                kVelocity.Unitize();
                pActor->m_kCollision1D4.m_bValid = true;
                kNormal = NiPoint3(kVelocity.x * -1.0f, kVelocity.y * -1.0f, kVelocity.z * -1.0f);
                pActor->m_kCollision1D4.m_kNormal.Pack(kNormal);
                ++pActor->m_sUnknown24;
                return;
            }
        }
        pActor->SetFootHeight(fFeet);
    }
    if (bFalls) {
        if (pActor->GetMovementBit(MOVEMENT_BIT_SLIDING)) pActor->SetSlopeSliding(false);
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER && !pActor->GetMovementBit(MOVEMENT_BIT_FALLING)) {
            pActor->JumpingFalling(true);
        } else if (!pActor->GetMovementBit(MOVEMENT_BIT_FALLING)) {
            pActor->JumpingFalling(true);
        }
    }
}

// Only the player, and only when told to: everything else may stay in the air.
void CollisionResolver::ClampFlying(MobileActor* pActor, bool bAnyHeight) {   // 0x00552de0
    if (bAnyHeight && pActor->m_cActorType == ACTOR_TYPE_PLAYER) ClampWalking(pActor, bAnyHeight);
}

void CollisionResolver::ClampFalling(MobileActor* pActor, bool bAnyHeight) {   // 0x00552a40
    pActor->m_uiActorFlags &= ~MOBILE_FLAG_GROUND_COLLISION;
    pActor->m_pCollidingReference = 0;
    if (!bAnyHeight && !IsMoved(pActor)) return;

    NiPoint3 kNormal(0.0f, 0.0f, 1.0f);
    float fHeight = -FLT_MAX;
    float fMiddleHeight = -FLT_MAX;
    Reference* pGround = 0;
    unsigned char ucCorners = 0;
    float fRise = g_fStepHeight;
    if (bAnyHeight) fRise = 0.0f;
    if (!FindGround(pActor, fRise, &pGround, &fHeight, &fMiddleHeight, &kNormal, &ucCorners)) return;
    if (fHeight == FLT_MAX || fHeight == -FLT_MAX) fHeight = fMiddleHeight;

    float fFeet = pActor->m_pReference->m_kPosition.z;
    NiPoint3 kNodeVelocity;
    kNodeVelocity = *GetNodeLocalVelocity(pActor->m_pReference->m_spSceneNode);
    if (pActor->GetCell() && !pActor->GetMovementBit(13) && pActor->m_aiEffectAttributes[EFFECT_ATTRIBUTE_WATER_WALKING] > 0) {
        float fWaterLevel = pActor->GetCell()->GetWaterLevel();
        if ((pActor->GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER) &&
            (pActor->m_pReference->m_kPosition.z <= fWaterLevel || fHeight < fWaterLevel)) {
            fHeight = pActor->GetCell()->GetWaterLevel() - 2.5f;
            pGround = 0;
        }
    }
    NiPoint3 kVelocity;
    kVelocity = *(NiPoint3*)pActor->m_afVelocity;
    float fSteps = pGround ? 1.0f : 3.0f;
    if (bAnyHeight || fFeet <= fHeight ||
        (kNodeVelocity.z < 0.0f && kNodeVelocity.z * pActor->m_fCollisionDeltaTime * 2.0f + pActor->GetReferencePosition()->z < fHeight) ||
        (kVelocity.z < 0.0f && kNodeVelocity.z <= 0.0f && kNodeVelocity.z > -1.0f &&
         kVelocity.z * pActor->m_fCollisionDeltaTime * fSteps + pActor->GetReferencePosition()->z < fHeight) ||
        (pActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FALLING &&
         fFeet - fHeight < (-pActor->m_afVelocity[2]) * pActor->m_fCollisionDeltaTime)) {
        if (fHeight == -FLT_MAX) {
            ReportWarning("Attempt to force a clamp to nothing!\nSetting objHeight to 0");
            fHeight = 0.0f;
        }
        pActor->m_uiActorFlags |= MOBILE_FLAG_GROUND_COLLISION;
        pActor->m_pCollidingReference = pGround;
        fFeet = fHeight + GROUND_GAP;
        if (pActor->GetActorBit(22)) pActor->SetSlopeSliding(!IsWalkableSlope(&kNormal));
        pActor->SetFootHeight(fFeet);
    }
}

void CollisionResolver::ClampSwimming(MobileActor* pActor, bool bAnyHeight) {   // 0x00552e00
    pActor->m_uiActorFlags &= ~MOBILE_FLAG_GROUND_COLLISION;
    pActor->m_pCollidingReference = 0;
    if (!bAnyHeight && !IsMoved(pActor)) return;

    float fWaterLevel = 0.0f;
    Cell* pInterior = g_pDataHandler->m_pCurrentInteriorCell;
    if (pInterior) {
        if (pInterior->m_uiCellFlags & CELL_FLAG_HAS_WATER) {
            fWaterLevel = pInterior->GetWaterLevel();
        } else {
            pActor->WaterImpact(false);
            return;
        }
    }
    if (!pActor->GetMovementBit(11) && pActor->m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP) {
        DebugTrace("actor %s is not swimming, but is trying to use clampswimming, clamping to max height to still be swimming",
            pActor->m_pReference->m_pBaseObject->GetObjectID());
        return;
    }

    NiPoint3 kNormal(0.0f, 0.0f, 1.0f);
    float fHeight = -FLT_MAX;
    float fMiddleHeight = -FLT_MAX;
    Reference* pGround = 0;
    unsigned char ucCorners = 0;
    float fRise = g_fStepHeight;
    if (bAnyHeight) fRise = 0.0f;
    float fSwimHeight = fWaterLevel - g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (pActor->m_usHeightRescaled * 0.03125f);
    if (FindGround(pActor, fRise, &pGround, &fHeight, &fMiddleHeight, &kNormal, &ucCorners) &&
        pActor->m_pReference->m_kPosition.z > fSwimHeight && fHeight > fSwimHeight && !pActor->IsPureSwimmer()) {
        pActor->m_uiActorFlags |= MOBILE_FLAG_GROUND_COLLISION;
        pActor->m_pCollidingReference = pGround;
        return;
    }

    float fFeet = pActor->m_pReference->m_kPosition.z;
    if (pActor->IsPureSwimmer()) {
        fSwimHeight = fWaterLevel - g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (pActor->m_usHeightRescaled * 0.03125f);
    }
    if (pActor->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FLOATING_UP) {
        fSwimHeight = fWaterLevel - GetHeight(pActor) * g_pWorldController->m_fDeadFloatScale;
    }
    if (fFeet < fHeight + GROUND_GAP) fFeet = fHeight + GROUND_GAP;
    if (fFeet < fSwimHeight) {
        pActor->SetFootHeight(fFeet);
        return;
    }
    ++pActor->m_sUnknown24;
    pActor->SetFootHeight(fSwimHeight);
    if (pActor->IsPureSwimmer()) {
        if (!pActor->m_kCollision1D4.m_bValid) {
            pActor->m_kCollision1D4.m_bValid = true;
            const NiPoint3& kImpulse = *(NiPoint3*)pActor->m_afImpulseVelocity;
            UnitVector kBack;
            kBack.x = kImpulse.x;
            kBack.y = kImpulse.y;
            kBack.z = kImpulse.z;
            kBack.Unitize();
            pActor->m_kCollision1D4.m_kNormal.Pack(NiPoint3(-kBack.x, -kBack.y, -kBack.z));
        }
        if (pActor->m_kLastGoodPosition.z < fSwimHeight) pActor->StepBack();
    }
}

// NiBound, what NiAVObject::GetWorldBound returns.
struct WorldBound {
    NiPoint3 m_kCenter;   // +0x00
    float m_fRadius;      // +0x0C
};

static inline WorldBound* GetBound(NiAVObject* pObject) { return (WorldBound*)pObject->GetWorldBound(); }

// What the actor stands on or falls towards is among the references near it
// and, outdoors, the land. The references are first tried under the middle of
// the actor; if that finds nothing near its feet, under its corners as well.
// The second walk counts a reference without a model, which the first one skips,
// so abFar is off by one after it: kept as in the original.
bool CollisionResolver::FindGround(MobileActor* pActor, float fRise, Reference** ppGround, float* pfHeight, float* pfMiddleHeight,
                                   NiPoint3* pNormal, unsigned char* pucCorners) {   // 0x00553180
    NiPoint3 kNormal = NiPoint3::ZERO;
    bool bFound = false;
    float fHeight = -FLT_MAX;
    bool abFar[MAX_NEARBY_REFERENCES];
    *ppGround = 0;
    *pfMiddleHeight = -FLT_MAX;
    *pfHeight = -FLT_MAX;
    *pNormal = NiPoint3::ZERO;
    *pucCorners = 0;
    NiPoint3 kPosition;
    kPosition = pActor->m_pReference->m_kPosition;
    int iCellX = 0;
    int iCellY = 0;
    IteratedList* pReferences = g_pDataHandler->GetCollisionReferenceList(&kPosition.x, &iCellX, &iCellY);
    if (pReferences) {
        IteratedList::Node* pCursor = pReferences->m_pCursor;
        int iIndex = 0;
        IteratedList::Node* pNode = pReferences->GetFirst();
        while (pNode) {
            Reference* pReference = (Reference*)pNode->m_pData;
            if (pReference) {
                NiNode* pRoot = pReference->m_spSceneCollisionRoot;
                if (!pRoot) pRoot = pReference->m_spSceneNode;
                if (!pRoot) {
                    pNode = pReferences->GetNext();
                    continue;
                }
                float fDeltaX = (kPosition.x - GetBound(pRoot)->m_kCenter.x);
                float fDeltaY = (kPosition.y - GetBound(pRoot)->m_kCenter.y);
                float fRadius = GetBound(pRoot)->m_fRadius;
                if (fDeltaX * fDeltaX + fDeltaY * fDeltaY - fRadius * fRadius < NEARBY_DISTANCE_SQUARED) {
                    abFar[iIndex++] = false;
                    if (pActor->FindDropPointOnCollider(fRise, pRoot, &fHeight, &kNormal.x) && fHeight > *pfMiddleHeight) {
                        *pfMiddleHeight = fHeight;
                        if (fHeight > *pfHeight) {
                            *pfHeight = fHeight;
                            *ppGround = pReference;
                            *pNormal = kNormal;
                            bFound = true;
                        }
                    }
                } else {
                    abFar[iIndex++] = true;
                }
            }
            pNode = pReferences->GetNext();
        }
        pReferences->m_pCursor = pCursor;
    }

    unsigned char ucCorners;
    if (!g_pDataHandler->m_pCurrentInteriorCell && pActor->DropObjectRayTests(fRise, 0, &fHeight, &kNormal, &ucCorners)) {
        if (fHeight > *pfHeight) {
            *pfHeight = fHeight;
            *pNormal = kNormal;
            *ppGround = 0;
            bFound = true;
            *pucCorners = ucCorners;
        }
        if (fHeight > *pfMiddleHeight) *pfMiddleHeight = fHeight;
    }

    if ((float)fabs(*pfHeight - kPosition.z) > GROUND_GAP && pReferences) {
        IteratedList::Node* pCursor = pReferences->m_pCursor;
        int iIndex = 0;
        IteratedList::Node* pNode = pReferences->GetFirst();
        while (pNode) {
            Reference* pReference = (Reference*)pNode->m_pData;
            if (pReference) {
                NiNode* pRoot = pReference->m_spSceneCollisionRoot;
                if (!pRoot) pRoot = pReference->m_spSceneNode;
                if (abFar[iIndex++]) {
                    pNode = pReferences->GetNext();
                    continue;
                }
                if (pActor->DropObjectRayTests(fRise, pRoot, &fHeight, &kNormal, &ucCorners) && fHeight > *pfHeight) {
                    *pfHeight = fHeight;
                    *pNormal = kNormal;
                    bFound = true;
                    *ppGround = pReference;
                }
                *pucCorners |= ucCorners;
            }
            pNode = pReferences->GetNext();
        }
        pReferences->m_pCursor = pCursor;
    }
    pActor->SetLastCollidePointZ(*pfHeight);
    pActor->SetFreeCorners(*pucCorners);
    return bFound;
}
