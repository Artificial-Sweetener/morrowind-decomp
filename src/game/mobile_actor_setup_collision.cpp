// MobileActor: making the boxes it collides as.
#include <game/actor.h>
#include <game/bounding_volume.h>
#include <game/collision_box_setup.h>
#include <game/collision_group.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/mobile.h>
#include <game/node_cast.h>
#include <game/node_propagation.h>
#include <game/race.h>
#include <game/reference.h>
#include <ni/NiPoint3.h>

extern float g_fStepHeight;             // 0x007b1e1c: 32

static inline Actor* GetActorOf(MobileActor* pMobile) { return (Actor*)pMobile->m_pReference->m_pBaseObject; }

// As MobileActor::IsPureSwimmer and IsPureFlyer.
static inline bool OnlySwims(MobileActor* pMobile) {
    bool bCanSwim = GetActorOf(pMobile)->CanSwim();
    if (!bCanSwim) return false;
    bool bCanWalk = GetActorOf(pMobile)->CanWalk();
    if (bCanWalk) return false;
    bool bCanFly = GetActorOf(pMobile)->CanFly();
    if (bCanFly) return false;
    return true;
}

static inline bool OnlyFlies(MobileActor* pMobile) {
    bool bCanFly = GetActorOf(pMobile)->CanFly();
    if (!bCanFly) return false;
    bool bCanWalk = GetActorOf(pMobile)->CanWalk();
    if (bCanWalk) return false;
    bool bCanSwim = GetActorOf(pMobile)->CanSwim();
    if (bCanSwim) return false;
    return true;
}

// Gives a box its place, how long its axes are and half its size.
static inline void SetBox(NiBoxBV* pBox, const NiPoint3& kCentre, float fWidthScale, float fHeightScale, float fSizeX, float fSizeY, float fSizeZ) {
    pBox->m_kCentre = kCentre;
    pBox->m_akAxes[0] = NiPoint3(fWidthScale, 0.0f, 0.0f);
    pBox->m_akAxes[1] = NiPoint3(0.0f, fWidthScale, 0.0f);
    pBox->m_akAxes[2] = NiPoint3(0.0f, 0.0f, fHeightScale);
    pBox->SetExtent(0, fSizeX);
    pBox->SetExtent(1, fSizeY);
    pBox->SetExtent(2, fSizeZ);
}

// Has the node tell the actor what it runs into.
static inline void WatchCollisions(MobileActor* pMobile, NiNode* pNode) {
    ShowBox((NiNode*)(IsNode(pNode) ? pNode : 0), g_pDataHandler->m_bShowActorDrawBounds);
    ((NodeCollision*)pNode)->m_pfnCollideCallback = CollideMobileActor;
    ((NodeCollision*)pNode)->m_pCollideUserData = pMobile;
}

// An actor that walks collides as two boxes: its whole size, and the part above
// the height of a step. The boxes undo the scale of the NPC's race. One that only
// swims or only flies has the single box of any other object.
void MobileActor::SetupCollision() {   // 0x0052b9d0
    if (!m_pReference) return;
    NiNode* pNode = m_pReference->m_spSceneNode;
    if (!pNode) return;
    NiPoint3 kMin;
    PhysicalObject* pObject = (PhysicalObject*)m_pReference->m_pBaseObject;
    pObject->GetBoundingBoxMin(&kMin);
    NiPoint3 kMax;
    GetPhysicalObject(m_pReference)->GetBoundingBoxMax(&kMax);
    float fSizeX = kMax.x - kMin.x;
    float fSizeY = kMax.y - kMin.y;
    float fSizeZ = kMax.z - kMin.z;
    m_usHeightRescaled = fSizeZ * 32.0f;
    if (!OnlySwims(this) && !OnlyFlies(this)) {
        m_uiActorFlags |= MOBILE_FLAG_USES_UNION_BV;
        float fStepHeight = g_fStepHeight;
        float fWidthScale = 1.0f;
        float fHeightScale = 1.0f;
        if (m_cActorType != ACTOR_TYPE_CREATURE) {
            Race* pRace = GetActorOf(this)->GetRace();
            int iFemale = GetActorOf(this)->IsFemale();
            m_usHeightRescaled = pRace->GetHeight(iFemale) * (m_usHeightRescaled * 0.03125f) * 32.0f;
            fWidthScale = 1.0f / pRace->GetWeightScale(iFemale);
            fHeightScale = 1.0f / pRace->GetHeight(iFemale);
        }
        float fRadius = GetBoundRadius(pNode);
        if (fRadius < MIN_BOUND_RADIUS) {
            pNode->Update(0.0f, false, true);
            fRadius = GetBoundRadius(pNode);
        }
        if (fSizeX <= 0.0f) fSizeX = fRadius;
        if (fSizeY <= 0.0f) fSizeY = fRadius;
        if (fSizeZ <= 0.0f) fSizeZ = fRadius;
        CalculateNPCWidth();
        m_afBoundSize[0] = fSizeX;
        m_afBoundSize[1] = fSizeY;
        m_fHeight = fSizeZ;
        NodeCollision* pCollision = (NodeCollision*)pNode;
        NiBoundingVolume* pVolume = pCollision->m_pModelVolume;
        if (!pVolume) {
            float fUpperHeight = fSizeZ - fStepHeight;
            if (fUpperHeight <= 0.0f) {
                m_uiActorFlags &= ~MOBILE_FLAG_USES_UNION_BV;
                ReportWarning("Step box height of 0 on %s", m_pReference->GetObjectID());
                MobileObject::SetupCollision();
                return;
            }
            NiPoint3 kCentre;
            kCentre = NiPoint3::ZERO;
            fSizeX *= 0.5f;
            fSizeY *= 0.5f;
            fSizeZ = fUpperHeight * 0.5f;
            kCentre.z += fStepHeight;
            kCentre.z += fSizeZ;
            kCentre.z += kMin.z;
            NiUnionBV* pUnion = new NiUnionBV;
            NiBoxBV* pUpperBox = new NiBoxBV(g_kUnitAll, NiPoint3::ZERO, g_kUnitX, g_kHeadingAxis, g_kVfxUpAxis);
            kCentre.z *= fHeightScale;
            SetBox(pUpperBox, kCentre, fWidthScale, fHeightScale, fSizeX, fSizeY, fSizeZ);
            fSizeZ = (fUpperHeight + fStepHeight) * 0.5f;
            kCentre = NiPoint3::ZERO;
            kCentre.z += fSizeZ;
            kCentre.z += kMin.z;
            kCentre.z *= fHeightScale;
            NiBoxBV* pBox = new NiBoxBV(g_kUnitAll, NiPoint3::ZERO, g_kUnitX, g_kHeadingAxis, g_kVfxUpAxis);
            SetBox(pBox, kCentre, fWidthScale, fHeightScale, fSizeX, fSizeY, fSizeZ);
            pUnion->AddVolume(pBox);
            pUnion->AddVolume(pUpperBox);
            SetPropagationModeOfAll(pNode, 0);
            pCollision->SetModelVolume(pUnion);
        }
        WatchCollisions(this, pNode);
        if (!m_pCollisionGroup) {
            m_pCollisionGroup = new CollisionGroup;
            m_pCollisionGroup->AddCollider(pNode, -1, 1);
        } else {
            ResetCollisionGroup();
        }
    } else {
        MobileObject::SetupCollision();
        CalculateNPCWidth();
    }
}
