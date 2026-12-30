// Spell projectiles leave the caster at the mean speed of the spell effects.
#include <game/actor_animation_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/magic_effect.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>
#include <math.h>

extern const float g_fPi;   // 0x0074b2b0: working name

float GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);   // 0x0053ad70

static inline bool IsActorReference(Reference* pReference) {
    if (pReference) {
        PhysicalObject* pBase = pReference->m_pBaseObject;
        switch (pBase->m_kObjectType.Get()) {
        case OBJECT_TYPE_CREATURE:
        case OBJECT_TYPE_CREATURE_CLONE:
        case OBJECT_TYPE_NPC:
        case OBJECT_TYPE_NPC_CLONE:
        case 0x54444350:   // PCDT
            return true;
        }
    }
    return false;
}

struct SpellVector : public NiPoint3 {
    void Set(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    // The launch calculation keeps X in the x87 stack and stores Y for the width scale.
    float StoreLateralOffset(float fX, float fY) {
        y = fY;
        return fX;
    }
    float GetForwardX(const NiMatrix3& kRotation, const float& fLength) {
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            float fX = kRotation.GetEntry(0, 1) * fInverse;
            float fY = kRotation.GetEntry(1, 1) * fInverse;
            return StoreLateralOffset(fX, fY);
        }
        y = 0.0f;
        return 0.0f;
    }
    void Normalize(const float& fLength) {
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x = fInverse * x;
            float fY = y;
            fY *= fInverse;
            y = fY;
            z = z * fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
    void OffsetFrom(const NiPoint3& kTarget) {
        const float fZ = kTarget.z + z;
        float fY = kTarget.y;
        fY += y;
        const float fX = kTarget.x + x;
        Set(fX, fY, fZ);
    }
    void Unitize() { Normalize((float)sqrt(x * x + y * y + z * z)); }
    float SquaredLength() const { return x * x + y * y + z * z; }
    float HorizontalSquared() const { return (x * x + y * y) + z * z; }
    void operator*=(float fScale) {
        x *= fScale;
        y *= fScale;
        z *= fScale;
    }
};

static inline float GetHorizontalSquared(const NiPoint3& kPoint, const NiPoint3& kOrigin) {
    SpellVector kShot;
    kShot.Set(kPoint.x - kOrigin.x, kPoint.y - kOrigin.y, kPoint.z - kOrigin.z);
    return kShot.HorizontalSquared();
}

static inline void GetDisplacement(const NiPoint3& kTo, const NiPoint3& kFrom, float& fDX, float& fDY, float& fDZ) {
    float fZ = kTo.z - kFrom.z;
    float fY = kTo.y - kFrom.y;
    float fX = kTo.x - kFrom.x;
    fDX = fX;
    fDY = fY;
    fDZ = fZ;
}

static inline NiMatrix3 GetPitch(ActorAnimationController* pController) { return pController->m_kUnknown70; }

void MobileSpellProjectile::LaunchProjectile(float fSpeed) {   // 0x00574230
    MagicSourceInstance* pInstance = g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(m_uiSpellInstanceSerial);
    WorldController* pWorld = g_pWorldController;
    Reference* pReference = m_pReference;
    NiNode* pModel = pReference->m_spSceneNode.m_pObject;
    MobileActor* pCaster = 0;
    ActorAnimationController* pController = 0;
    float fMaxSpeed = pWorld->GetFloatGameSetting(GMST_fTargetSpellMaxSpeed);
    float fMeanSpeed = 0.0f;
    int iCount = 0;
    for (int i = 0; i < 8; i++) {
        if (pInstance->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID != -1) {
            NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
            int iEffect = pInstance->m_kSourceCombo.GetSourceEffects()[i].m_sEffectID;
            MagicEffect* pEffect = pData->GetMagicEffect(iEffect);
            // The MEDT block starts at the school field. The original tests both addresses.
            if (pEffect && &pEffect->m_iSchool) {
                fMeanSpeed += pEffect->m_fSpeed;
                iCount++;
            }
        }
    }
    if (iCount) fMeanSpeed /= iCount;
    if (fMeanSpeed <= 0.0f) fMeanSpeed = fSpeed > 0.0f ? fSpeed : 1.0f;
    if (fMaxSpeed <= 0.0f) fMaxSpeed = 1000.0f;
    m_fInitialSpeed = fMeanSpeed * fMaxSpeed;
    m_fRotationSpeed = g_fPi * fMeanSpeed;

    if (!pInstance->m_pCaster) {
        ReportError("Spell projectile's spell has no caster.");
        return;
    }
    MobileObject* pMobile = pInstance->m_pCaster->GetAttachedMobileObject();
    if (IsActorReference(pInstance->m_pCaster)) pCaster = (MobileActor*)pMobile;
    NiMatrix3 kRotation(g_kDefaultOrientation);
    NiMatrix3 kYaw(g_kDefaultOrientation);
    NiMatrix3 kPitch(g_kDefaultOrientation);
    SpellVector kTarget;
    NiPoint3 kOrigin;
    MobileActor* pTarget = 0;
    if (pCaster) {
        float fHeight = (float)pCaster->m_usHeightRescaled * 0.03125f;
        pController = pCaster->GetAnimationController();
        kRotation = pCaster->GetOrientation();
        SpellVector& kOffset = kTarget;
        kOrigin = NODE_TRANSFORM(pInstance->m_pCaster->m_spSceneNode)->m_kWorldPosition;
        pTarget = pCaster->m_kActionData.m_pTarget;
        float fForwardX = kOffset.GetForwardX(kRotation, (float)sqrt(
            kRotation.GetEntry(1, 1) * kRotation.GetEntry(1, 1)
            + kRotation.GetEntry(2, 1) * kRotation.GetEntry(2, 1)
            + kRotation.m_pEntry[0][1] * kRotation.m_pEntry[0][1]));
        float fWidth = (float)pCaster->m_usWidthRescaled * 0.03125f;
        float fOffsetX = fForwardX * fWidth;
        kOffset.y *= fWidth;
        kOffset.z = fHeight * 0.7f;
        const float fX = fOffsetX + kOrigin.x;
        kOrigin.x = fX;
        kOrigin.y += kOffset.y;
        float fZ = kOrigin.z;
        fZ += kOffset.z;
        kOrigin.z = fZ;
    } else {
        SpellVector kMax;
        pInstance->m_pCaster->GetBoundingBoxMin(&kTarget);
        pInstance->m_pCaster->GetBoundingBoxMax(&kMax);
        kRotation = NODE_TRANSFORM(pInstance->m_pCaster->m_spSceneNode)->GetLocalRotation();
        kOrigin = NODE_TRANSFORM(pInstance->m_pCaster->m_spSceneNode)->m_kWorldPosition;
    }
    // A spell with its own target takes precedence over the caster's combat target.
    if (pInstance->m_pTarget) pTarget = (MobileActor*)pInstance->m_pTarget->GetAttachedMobileObject();
    if (pCaster && pCaster->m_cActorType == ACTOR_TYPE_PLAYER) {
        kYaw = pController->ActorAnimationController::GetRotation();
        kPitch = GetPitch(pController);
    } else if (pTarget && !pTarget->IsDyingOrDeadAnim()) {
        SpellVector kDirection;
        const NiPoint3& kPosition = *pTarget->GetReferencePosition();
        kTarget.x = kPosition.x;
        kTarget.y = kPosition.y;
        float fTargetZ = kPosition.z;
        float fHeight = (float)pTarget->m_usHeightRescaled;
        fHeight *= 0.03125f;
        kTarget.z = fTargetZ + fHeight * 0.5f;
        float fMovement = pTarget->m_fThisFrameDistanceMoved;
        float fFramesPerSecond = g_pWorldController->m_fFramesPerSecond;
        float fTargetSpeed = fFramesPerSecond * fMovement * 1.25f;
        float fDX, fDY, fDZ;
        GetDisplacement(kTarget, kOrigin, fDX, fDY, fDZ);
        float fDistance = (float)sqrt(fDX * fDX + fDY * fDY);
        if (pTarget == g_pWorldController->GetMobilePlayer()) {
            kDirection = *(const SpellVector*)pTarget->m_afThisFrameDeltaPosition;
        } else {
            const NiPoint3& kDestination = pTarget->m_kActionData.m_kWalkDestination;
            kDirection.Set(kDestination.x - kTarget.x, kDestination.y - kTarget.y, kDestination.z - kTarget.z);
        }
        float fRange;
        if (pCaster) fRange = GetDistance(&kTarget, pCaster->GetReferencePosition());
        else fRange = GetDistance(&kTarget, &kOrigin);
        // An actor without an animation controller bypasses the range and speed tests.
        if (pCaster && (!pController || (fRange > 512.0f && fTargetSpeed > 1.0f
                                      && kDirection.SquaredLength() > 1.0f))) {
            kDirection.z = 0.0f;
            kDirection.Unitize();
            // Use the distance to the first predicted point to refine the flight time.
            float fTime = fDistance / m_fInitialSpeed;
            float fLead = fTime * fTargetSpeed;
            const float fLeadY = kDirection.y * fLead;
            float fLeadX = fLead;
            fLeadX *= kDirection.x;
            float fAimY = kTarget.y;
            fAimY += fLeadY;
            float fAimX = kTarget.x + fLeadX;
            float fY = fAimY - kOrigin.y;
            float fX = fAimX - kOrigin.x;
            float fCorrection = (float)sqrt(fY * fY + fX * fX) / fDistance * fTime * fTargetSpeed;
            const float fStepZ = fCorrection * kDirection.z;
            float fStepY = kDirection.y;
            fStepY *= fCorrection;
            const float fStepX = fCorrection * kDirection.x;
            kDirection.Set(fStepX, fStepY, fStepZ);
            kDirection.OffsetFrom(kTarget);
            kYaw.MakeZRotation((float)atan2(kDirection.x - kOrigin.x, kDirection.y - kOrigin.y));
            if (!g_pDataHandler->GetCurrentCell()->IsInterior()) {
                g_pDataHandler->GetLandHeightAtPosition(&kDirection, &fDZ);
                float fHeight = (float)pTarget->m_usHeightRescaled * 0.03125f;
                fDZ += fHeight * 0.5f;
                fDZ -= kOrigin.z;
            }
            // Keep the vertical difference for pitch and measure the horizontal range.
            kDirection.z = kOrigin.z;
            float fSquared = GetHorizontalSquared(kDirection, kOrigin);
            const float& fLength = (float)sqrt(fSquared);
            kPitch.MakeXRotation(-(float)atan2(fDZ, fLength));
        } else {
            kPitch.MakeXRotation(-(float)atan2(fDZ, fDistance));
            kYaw.MakeZRotation((float)atan2(fDX, fDY));
        }
    } else if (pController) {
        kYaw = pController->ActorAnimationController::GetRotation();
        kPitch = GetPitch(pController);
    }
    kRotation = kYaw * kPitch;
    NODE_TRANSFORM(pModel)->SetLocalPosition(NiPoint3::ZERO);
    NODE_TRANSFORM(pModel)->m_kWorldPosition = NiPoint3::ZERO;
    NODE_TRANSFORM(pModel)->SetLocalRotation(kRotation);
    NODE_TRANSFORM(pModel)->SetLocalPosition(kOrigin);
    SetPosition(&kOrigin.x);

    NiNode* pNode = AsNode(pModel);
    if (!pNode) ReportWarning("SpellProjectile::Aim() :  Bad Node Pointer for Model");
    int iChildren = NODE_CHILDREN(pNode)->GetSize();
    for (int j = 0; j < iChildren; j++) {
        NiPointer<NiAVObject> spChild = NODE_CHILDREN(pNode)->GetAt(j);
        if (!spChild) continue;
        NiAVObject* pParticles = IsKindOf(spChild.m_pObject, &NiBSParticleNode::m_RTTI) ? spChild.m_pObject : 0;
        if (!pParticles) continue;
        NODE_TRANSFORM(pParticles)->SetLocalPosition(kOrigin);
    }
    SpellVector& kVelocity = *(SpellVector*)m_afVelocity;
    kVelocity.x = kRotation.m_pEntry[0][1];
    kVelocity.y = kRotation.m_pEntry[1][1];
    kVelocity.z = kRotation.m_pEntry[2][1];
    *(SpellVector*)m_afVelocity *= m_fInitialSpeed;
    SetConstantVelocity(*(NiPoint3*)m_afVelocity);
}
