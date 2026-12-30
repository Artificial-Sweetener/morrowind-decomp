#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/animation_data.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/weapon.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>
#include <math.h>

float GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);   // 0x0053ad70: working name

// Keep the two normalizations separate. The horizontal path rereads Y after the dot product.
struct ShotVector : public NiPoint3 {
    ShotVector() {}
    ShotVector(const NiPoint3& kPoint) { x = kPoint.x; y = kPoint.y; z = kPoint.z; }

    void Set(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    double AimLength() const { return sqrt((y * y + z * z) + x * x); }
    float GetX() const { return x; }
    float GetZ() const { return z; }
    float GetY() const { return y; }
    float Dot(const NiPoint3& kOther) const { return x * kOther.x + (z * kOther.z + y * kOther.y); }
    ShotVector operator*(float fScale) const {
        ShotVector kResult;
        kResult.Set(x * fScale, y * fScale, z * fScale);
        return kResult;
    }
    ShotVector operator+(const NiPoint3& kOther) const {
        ShotVector kResult;
        kResult.Set(x + kOther.x, y + kOther.y, z + kOther.z);
        return kResult;
    }
    void operator*=(float fScale) {
        x = GetX() * fScale;
        y = GetY() * fScale;
        z = GetZ() * fScale;
    }

    void NormalizeHorizontal(const float& fLength) {
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x *= fInverse;
            y *= fInverse;
            z *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
    void NormalizeForward(const float& fLength) {
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            float fX = x;
            x = fX * fInverse;
            y = GetY() * fInverse;
            z = GetZ() * fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
    void UnitizeForward() {
        NormalizeForward((float)sqrt(x * x + y * y + z * z));
    }
    void UnitizeHorizontal() {
        NormalizeHorizontal((float)sqrt(x * x + GetY() * GetY() + z * z));
    }
};

// The node and the projectile each take a point at the end of this offset.
struct LaunchPoint : public NiPoint3 {
    LaunchPoint(const NiPoint3& kPoint) {
        x = kPoint.x;
        y = kPoint.y;
        z = kPoint.z;
    }

    NiPoint3 operator+(const NiPoint3& kOther) const {
        return NiPoint3(x + kOther.x, y + kOther.y, z + kOther.z);
    }
};

static inline ShotVector Difference(const NiPoint3& kLeft, const NiPoint3& kRight) {
    ShotVector kResult;
    kResult.Set(kLeft.x - kRight.x, kLeft.y - kRight.y, kLeft.z - kRight.z);
    return kResult;
}

static inline bool HasDestination(const NiPoint3& kDestination) {
    return kDestination.x != NiPoint3::ZERO.x || kDestination.y != NiPoint3::ZERO.y || kDestination.z != NiPoint3::ZERO.z;
}

static inline float ShotDistance(float fX2, float fY2, float fZ) {
    return (float)sqrt(fZ * fZ + fX2 + fY2);
}

// Copy the nocked projectile into flight. The player aims with the camera,
// while other actors lead a moving target along its path.
void MobileProjectile::InitStats(float fSwing, float fDamage) {   // 0x00572970
    NiPoint3 kStart = NiPoint3::ZERO;
    MobileActor* pActor = m_pFiringActor;
    if (pActor && !pActor->IsDyingOrDeadAnim() && m_pFiringWeapon && pActor->m_kActionData.m_pNockedProjectile) {
        if (m_pReference->m_spSceneNode) {
            kStart = NODE_TRANSFORM(m_pReference->m_spSceneNode)->m_kWorldPosition;
        }
        MobileActor* pTarget = pActor->m_kActionData.m_pTarget;
        NiMatrix3 kRotation(NODE_TRANSFORM(pActor->m_pReference->m_spSceneNode)->m_kWorldRotation);
        LaunchPoint kOrigin = NODE_TRANSFORM(pActor->GetReference()->GetSceneNode())->GetWorldPosition();
        if (pActor->m_cActorType == ACTOR_TYPE_PLAYER) {
            NiMatrix3 kPitch(pActor->GetAnimationController()->m_kUnknown70);
            kRotation = pActor->GetOrientation() * kPitch;
        }

        MobileProjectile* pProjectile = new MobileProjectile(*pActor->m_kActionData.m_pNockedProjectile);
        NodeTransform* pNode = NODE_TRANSFORM(pProjectile->m_pReference->m_spSceneNode);
        delete pActor->m_kActionData.m_pNockedProjectile;
        pActor->m_kActionData.m_pNockedProjectile = 0;

        float fActorHeight = (float)pActor->m_usHeightRescaled * 0.03125f;
        kOrigin.z += fActorHeight * 0.9f;
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER && (!pTarget || pTarget->IsDyingOrDeadAnim())) {
            kRotation = pActor->GetOrientation();
        } else if (pActor->m_cActorType != ACTOR_TYPE_PLAYER) {
            NiMatrix3 kPitch(g_kDefaultOrientation);
            NiMatrix3 kYaw(g_kDefaultOrientation);
            WeaponData* pData = (WeaponData*)&pProjectile->m_pFiringWeapon->m_fWeight;
            float fMaxSpeed = g_pWorldController->GetFloatGameSetting(GMST_fThrownWeaponMaxSpeed);
            if (pData->m_cWeaponType >= WEAPON_TYPE_BOW && pData->m_cWeaponType <= WEAPON_TYPE_CROSSBOW) {
                if (pActor->m_pReadiedAmmo) {
                    pData = (WeaponData*)&((Weapon*)pActor->m_pReadiedAmmo->m_pObject)->m_fWeight;
                }
                fMaxSpeed = g_pWorldController->GetFloatGameSetting(GMST_fProjectileMaxSpeed);
            }
            float fSpeed = pData->m_fSpeed;
            if (fSpeed < 1.0f) fSpeed = 1.0f;
            if (fMaxSpeed < 1.0f) fMaxSpeed = 1000.0f;
            float fProjectileSpeed = fSpeed * fMaxSpeed;

            ShotVector kTarget = *pTarget->GetReferencePosition();
            float fTargetSpeed = g_pWorldController->m_fFramesPerSecond * pTarget->m_fThisFrameDistanceMoved * 1.25f;
            float fDX = kTarget.x - kOrigin.x;
            float fDY = kTarget.y - kOrigin.y;
            float fDZ = kTarget.z - kOrigin.z;
            float fY2 = fDY * fDY;
            float fX2 = fDX * fDX;
            float fDistance = ShotDistance(fX2, fY2, fDZ);
            const NiPoint3& kDestination = pTarget->m_kActionData.m_kWalkDestination;
            ShotVector kDirection;
            if (HasDestination(kDestination)) {
                kDirection = Difference(kDestination, kTarget);
            } else {
                kDirection = kTarget;
            }

            if (GetDistance(&kTarget, pActor->GetReferencePosition()) > 512.0f && fTargetSpeed > 1.0f
                && kDirection.Dot(kDirection) > 1.0f) {
                kDirection.z = 0.0f;
                kDirection.UnitizeHorizontal();

                // Refine the lead using the distance to the first aim point.
                // VC6 keeps a separate copy of the range for the flight time.
                float fTravelTime = ShotDistance(fX2, fY2, fDZ) / fProjectileSpeed;
                float fHeight = 1.0f;
                ShotVector kAim;
                kAim = kTarget + kDirection * (fTravelTime * fTargetSpeed);
                ShotVector kToAim;
                kToAim.Set(kAim.x - kOrigin.x, kAim.y - kOrigin.y, kAim.z - kOrigin.z);
                float fAimDistance = (float)kToAim.AimLength();
                if (fAimDistance < fProjectileSpeed) fHeight = 0.7f;
                float fCorrection = fAimDistance / fDistance * fTravelTime * fTargetSpeed;
                ShotVector kPredicted;
                kPredicted = kTarget + kDirection * fCorrection;
                float fAimX = kPredicted.x - kOrigin.x;
                float fAimY = kPredicted.y - kOrigin.y;
                kYaw.MakeZRotation((float)atan2(fAimX, fAimY));
                ShotVector kShot = Difference(kPredicted, kOrigin);
                float fLength = (float)kShot.AimLength();
                float fAimHeight = (float)pTarget->m_usHeightRescaled * 0.03125f;
                kPitch.MakeXRotation(-(float)atan2(fAimHeight * fHeight + kTarget.z - kOrigin.z,
                                                   fLength));
                kRotation = kYaw * kPitch;
            } else {
                float fFlatDistance = (float)sqrt(fX2 + fY2);
                kPitch.MakeXRotation(-(float)atan2(((float)pTarget->m_usHeightRescaled * 0.03125f) * 0.7f + kTarget.z - kOrigin.z,
                                                   fFlatDistance));
                kRotation = pActor->GetOrientation() * kPitch;
            }
        }
        pNode->SetLocalRotation(kRotation);
        if (pActor->m_cActorType != ACTOR_TYPE_PLAYER) {
            pActor->GetAnimationAttachment()->SetSpineAngle(kRotation.m_pEntry[2][1]);
        }

        if (kStart.x == 0.0f && kStart.y == 0.0f && kStart.z == 0.0f) {
            ShotVector kForward;
            kForward.x = kRotation.m_pEntry[0][1];
            kForward.y = kRotation.m_pEntry[1][1];
            kForward.z = kRotation.m_pEntry[2][1];
            kForward.UnitizeForward();
            float fWidth = (float)pActor->m_usWidthRescaled * 0.03125f;
            float fOffset = fWidth * 0.7f;
            kForward *= fOffset;
            // The scene node has no starting position. Launch just ahead of the actor.
            pNode->SetLocalPosition(kOrigin + kForward);
            NiPoint3 kPosition = kOrigin + kForward;
            pProjectile->SetPosition(&kPosition.x);
        } else {
            pNode->SetLocalPosition(kStart);
            pProjectile->SetPosition(&kStart.x);
        }
        pProjectile->InitPhysics(fSwing, fDamage);
    } else {
        delete pActor->m_kActionData.m_pNockedProjectile;
        pActor->m_kActionData.m_pNockedProjectile = 0;
    }
}
