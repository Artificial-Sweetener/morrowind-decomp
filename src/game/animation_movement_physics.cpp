// ActorAnimationController::MovementPhysics: how fast an actor moves this frame,
// from the animation or from its speed, the way it is headed, water and wind.
#include <math.h>
#include <stdlib.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/input_controller.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/ui.h>
#include <ni/NiPoint3.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

// Settings and groups that only this file asks for by number.
enum {
    GMST_sNotifyMessage59 = 0x238,   // shown when the actor carries too much to move
    GMST_fJumpMoveBase = 0x3C5,
    GMST_fJumpMoveMult = 0x3C6,
    GMST_fStromWindSpeed = 0x3D1,
    GMST_fStromWalkMult = 0x3D2,
    GMST_fWereWolfRunMult = 0x4D5
};
enum { ANIM_GROUP_HIT_1 = 0x13, ANIM_GROUP_SWIM_HIT_3 = 0x1A };

#define JOYSTICK_AXIS_SCALE 0.02f    // full speed from half way out
#define UP_SPEED 0.35f               // rising and sinking, of the speed ahead
#define SIDE_SPEED 0.75f
#define BACK_SPEED 0.75f
#define HEIGHT_SCALE 0.03125f        // of m_usHeightRescaled

extern Sound* g_pWolfRunSound;   // 0x007cff38: working name; playing while the player runs as a werewolf

// What NiAVObject::m_pkVelocities points at.
struct NodeVelocities {
    NiPoint3 m_kLocal;
    NiPoint3 m_kWorld;
};

// The vector this function works with. Working type: only the operations seen here.
struct MovementVector : public NiPoint3 {
    MovementVector() {}
    MovementVector(const NiPoint3& k) { x = k.x; y = k.y; z = k.z; }
    MovementVector(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    MovementVector& operator=(const NiPoint3& k) { x = k.x; y = k.y; z = k.z; return *this; }
    void operator*=(float f) { x *= f; y *= f; z *= f; }
    void operator+=(const NiPoint3& k) { x += k.x; y += k.y; z += k.z; }
    void operator-=(const NiPoint3& k) { x -= k.x; y -= k.y; z -= k.z; }
    MovementVector operator*(float f) const { return MovementVector(x * f, y * f, z * f); }
    MovementVector operator/(float f) const {
        float fInverse = 1.0f / f;
        return MovementVector(x * fInverse, y * fInverse, z * fInverse);
    }
    MovementVector operator-() const { return MovementVector(-x, -y, -z); }
    float Dot(const NiPoint3& k) const { return x * k.x + y * k.y + z * k.z; }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    // Makes the length 1, the zero vector when it is tiny, and returns the old one.
    float Unitize() { return Unitize((float)GetLength()); }
    // The same for a direction whose length is not needed. The brackets round z
    // decide the order in which VC6 adds the squares.
    void Normalize() {
        float fLength = (float)sqrt(x * x + y * y + (z) * (z));
        Unitize(fLength);
    }

private:
    float Unitize(float fLength) {
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            *this *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
            fLength = 0.0f;
        }
        return fLength;
    }
};

static inline void GetColumn(const NiMatrix3& kMatrix, int iColumn, MovementVector& kResult) {
    kResult.x = kMatrix.m_pEntry[0][iColumn];
    kResult.y = kMatrix.m_pEntry[1][iColumn];
    kResult.z = kMatrix.m_pEntry[2][iColumn];
}

static inline const NiPoint3& GetWorldVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? ((NodeVelocities*)pNode->m_pkVelocities)->m_kWorld : NiPoint3::ZERO;
}

static inline const NiPoint3& GetLocalVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? ((NodeVelocities*)pNode->m_pkVelocities)->m_kLocal : NiPoint3::ZERO;
}

static inline Reference* GetFirstPersonReference(MobilePlayer* pPlayer) {
    return pPlayer->m_pFirstPersonReference;
}

static inline Statistic& GetEncumbrance(MobileActor* pActor) {
    return pActor->m_kEncumbrance;
}

static inline void ShowTooHeavy() {
    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage59), 0, true);
}

// Moves the actor by its speed or by the animation's own movement: ahead or back,
// then sideways. Airborne actors steer by their acrobatics, swimmers and flyers
// rise or sink, and the wind pushes what floats and helps or hinders what walks.
void ActorAnimationController::MovementPhysics() {   // 0x0053e270
    if (!m_pMobileActor) return;
    MovementVector kMove;
    kMove = NiPoint3::ZERO;
    NiMatrix3 kRotation = GetRotation();
    MovementVector kRight, kForward, kUp;
    GetColumn(kRotation, 0, kRight);
    GetColumn(kRotation, 1, kForward);
    GetColumn(kRotation, 2, kUp);
    float fDeltaTime = g_pWorldController->m_fDeltaTime;
    float fSpeed = CalculateMovementSpeed() * m_fSpeedMultiplier * fDeltaTime;

    if (m_pMobileActor->m_cActorType == ACTOR_TYPE_PLAYER) {
        if (!m_pMobileActor->GetActorBit(MOBILE_BIT_UNDERWATER) && !m_pMobileActor->IsDyingOrDeadAnim()
            && m_pMobileActor->GetActorBit(MOBILE_BIT_WEREWOLF) && m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)
            && !m_pMobileActor->GetActorBit(MOBILE_BIT_WEAPON_DRAWN)) {
            fSpeed *= g_pWorldController->GetFloatGameSetting(GMST_fWereWolfRunMult);
            if (!g_pWolfRunSound) {
                g_pWolfRunSound = g_pDataHandler->m_pNonDynamicData->FindSound("WolfRun");
                if (g_pWolfRunSound) {
                    g_pDataHandler->AddSound(g_pWolfRunSound, m_pMobileActor->m_pReference, 1,
                        g_pWorldController->m_pAudioController->m_ucVolumeFootsteps
                            * g_pWorldController->m_pAudioController->m_ucVolumeMaster / 250, 1.0f, false, 0);
                }
            }
        } else if (g_pWolfRunSound) {
            g_pDataHandler->RemoveSound(g_pWolfRunSound, m_pMobileActor->m_pReference);
            g_pWolfRunSound = 0;
        }
    }

    kRight *= fSpeed;
    // The original tests this too, and has the same factor for both.
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)) kRight *= SIDE_SPEED;
    else kRight *= SIDE_SPEED;
    kForward *= fSpeed;
    kUp *= fSpeed * UP_SPEED;

    if ((m_pMobileActor->m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && fSpeed == 0.0f
        && m_pMobileActor->m_cActorType == ACTOR_TYPE_PLAYER && !UI_CountNotifyMenus()) {
        ShowTooHeavy();
    } else if (m_iShouldJump) {
        if (GetEncumbrance(m_pMobileActor).GetCurrent() > GetEncumbrance(m_pMobileActor).GetBase()) {
            m_iShouldJump = 0;
            if (m_pMobileActor->m_cActorType == ACTOR_TYPE_PLAYER && !UI_CountNotifyMenus()) ShowTooHeavy();
        }
    }

    GetMovementDelta(&kMove);
    bool bStaysInPlace = false;
    if (m_ucAnimGroupMovement != 0xFF
        && m_pAnimationData == GetFirstPersonReference(g_pWorldController->GetMobilePlayer())->GetAttachedAnimationData()
        && m_pAnimationData->m_asApproxRootTravelDistances[m_ucAnimGroupMovement] == 0) {
        bStaysInPlace = true;
    }

    if (m_pMobileActor->m_usMovementFlags & MOVEMENT_ANY_DIRECTION) {
        unsigned char ucGroup = m_pAnimationData->GetCurrentGroup(ANIM_PART_LOWER_BODY);
        if (!(ucGroup >= ANIM_GROUP_HIT_1 && ucGroup <= ANIM_GROUP_SWIM_HIT_3) && !m_pMobileActor->IsKnockedDown() && !m_pMobileActor->IsKnockedOut()) {
            if (m_pMobileActor->m_cActorType == ACTOR_TYPE_PLAYER) {
                int iSideways = g_pWorldController->m_pInputController->GetJoystickAxis(0, 1);
                int iAhead = g_pWorldController->m_pInputController->GetJoystickAxis(0, 2);
                if (iSideways) {
                    float fPart = abs(iSideways) * JOYSTICK_AXIS_SCALE;
                    if (fPart < 1.0f) kRight *= fPart;
                }
                if (iAhead) {
                    float fPart = abs(iAhead) * JOYSTICK_AXIS_SCALE;
                    if (fPart < 1.0f) kForward *= fPart;
                }
            }
            if (!m_ucUseAnimationDelta || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING)
                || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FALLING) || m_ucAnimGroupMovement == 0xFF || bStaysInPlace) {
                if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FORWARD)) {
                    kMove = kForward;
                } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_BACK)) {
                    kForward = -(kForward * BACK_SPEED);
                    kMove = kForward;
                }
            }
            if (!m_ucUseAnimationDelta || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING)
                || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FALLING) || m_ucAnimGroupMovement == 0xFF
                || (m_pMobileActor->m_usMovementFlags & (MOVEMENT_FORWARD | MOVEMENT_BACK)) || bStaysInPlace) {
                if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_LEFT)) {
                    kMove -= kRight;
                } else if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RIGHT)) {
                    kMove += kRight;
                }
            }
        }
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING) || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FALLING)) {
            float fAcrobatics = m_pMobileActor->GetSkillValue(SKILL_ACROBATICS);
            float fControl = fAcrobatics * g_pWorldController->GetFloatGameSetting(GMST_fJumpMoveMult) * 0.01f
                + g_pWorldController->GetFloatGameSetting(GMST_fJumpMoveBase);
            if (fControl > 1.0f) fControl = 1.0f;
            kMove *= fControl;
        }
        if ((m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING) || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FLYING))
            && m_pMobileActor->m_cActorType != ACTOR_TYPE_PLAYER && !(m_pMobileActor->m_fSteerAwayTime > 0.0f)) {
            Reference* pReference = m_pMobileActor->m_pReference;
            NiNode* pNode = pReference->m_spSceneNode;
            // Compares a height with a velocity, as the original does.
            float fTarget = GetWorldVelocity(pNode).z + GetLocalVelocity(pNode).z;
            if (fTarget != 0.0f) {
                float fHeight = pReference->m_kPosition.z;
                float fNear = 32.0f;
                if (m_pMobileActor->m_fThisFrameDistanceMoved > 32.0f) fNear = m_pMobileActor->m_fThisFrameDistanceMoved;
                if ((float)fabs(fHeight - fTarget) > fNear) {
                    if (fTarget < fHeight) kMove.z -= kUp.z;
                    else kMove.z += kUp.z;
                }
            }
        }
    }

    bool bFloats = false;
    if (m_pMobileActor->IsUnderwater(64.0f)
        && m_pMobileActor->GetReference()->m_kPosition.z
            + (m_pMobileActor->m_usHeightRescaled * HEIGHT_SCALE) * g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) <= GetCurrentWaterLevel()
        && m_pMobileActor->GetReference()->m_kPosition.z + m_pMobileActor->m_usHeightRescaled * HEIGHT_SCALE >= GetCurrentWaterLevel()) {
        bFloats = true;
    }
    if ((m_fUnknownA0 != 0.0f && (m_pMobileActor->m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && !m_pMobileActor->IsUnderwater(64.0f))
        || bFloats) {
        MovementVector kWind;
        g_pWorldController->m_pWeatherController->GetWindVelocity(*(WindVector*)&kWind);
        float fWind = g_pWorldController->m_pWeatherController->GetBlendedWindSpeed() / g_pWorldController->GetFloatGameSetting(GMST_fStromWindSpeed);
        kWind.Normalize();
        if (!(m_pMobileActor->m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && bFloats) {
            float fDrift = fWind * fDeltaTime * 10.0f;
            kMove.x += kWind.x * fDrift;
            kMove.y += kWind.y * fDrift;
        } else {
            float fDistance = kMove.Unitize();
            float fWithWind = kMove.Dot(kWind);
            kMove *= (fWithWind * g_pWorldController->GetFloatGameSetting(GMST_fStromWalkMult) + 1.0f) * fDistance;
        }
    }

    if (fDeltaTime > 0.0f) {
        kMove *= m_pMobileActor->m_pReference->GetScale();
        kMove *= m_pMobileActor->GetActorBase()->GetScale();
        MovementVector kVelocity(kMove / fDeltaTime);
        m_pMobileActor->UpdateInstantVelocity(kVelocity);
        if (m_iShouldJump == 1) Jump();
    }
}
