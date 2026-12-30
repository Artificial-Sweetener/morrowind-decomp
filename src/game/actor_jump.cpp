// ActorAnimationController::Jump.
#include <math.h>
#include <game/actor_animation_controller.h>
#include <game/attack_state.h>
#include <game/game_setting_ids.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/unit_vector.h>
#include <game/world_controller.h>

// What a point of the Jump effect adds.
const int JUMP_EFFECT_SPEED = 64;

// A direction in the plane, one long. Working type.
struct FlatDirection : public NiPoint3 {
    void operator=(const NiPoint3& k) {
        x = k.x;
        y = k.y;
        z = k.z;
    }
    float GetX() const { return x; }
    float GetY() const { return y; }
    void Unitize() {
        float fLength = (float)sqrt(GetX() * GetX() + GetY() * GetY());
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x = GetX() * fInverse;
            y = GetY() * fInverse;
            z *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
};

static inline const NiPoint3& GetVelocity(NiAVObject* pNode) {
    return pNode->m_pkVelocities ? *(const NiPoint3*)pNode->m_pkVelocities : NiPoint3::ZERO;
}

// The speed is that of the Acrobatics skill and the Jump effect, less for a loaded or
// a tired actor and more for one that runs. A jump while moving goes up and forward at
// 45 degrees.
//
// NOT MATCHING YET (0x00541ca0): 899 bytes, 2 of them different. The original keeps the
// Y of the direction in kMove while it finds the length; ours keeps it in the
// temporary that kMove is set from, 12 bytes further on the stack. Setting kMove
// without a temporary gives the right place but not the original's order of the two
// squares. Tried: constructors, setters, getters and dot products for the length,
// with the vector unitized in place, through a pointer and returned by value.
void ActorAnimationController::Jump() {   // 0x00541ca0
    m_iShouldJump = 2;
    {
        UnitVector kMoved(*(NiPoint3*)m_pMobileActor->m_afThisFrameDeltaPosition);
        if (!g_pWorldController->m_bCollisionEnabled) return;
        if (!m_pMobileActor->IsNotKnockedDownOrOut() || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FALLING) ||
            m_pMobileActor->GetMovementBit(MOVEMENT_BIT_FLYING)) return;
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SLIDING) && (float)kMoved.GetLength() > 0.01f) return;
        if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_JUMPING) || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_SWIMMING)) return;
        if (m_pMobileActor->IsDyingOrDeadAnim()) return;
    }

    float fSkill = m_pMobileActor->GetSkillValue(SKILL_ACROBATICS);
    float fExtraSkill = 0.0f;
    float fMultiplier = g_pWorldController->GetFloatGameSetting(GMST_fJumpAcroMultiplier);
    if (fSkill > 50.0) {
        fExtraSkill = fSkill - 50.0f;
        fSkill = 50.0f;
    }
    float fSpeed = g_pWorldController->GetFloatGameSetting(GMST_fJumpAcrobaticsBase) + (float)pow(fSkill / 15.0f, fMultiplier);
    if (fExtraSkill > 0.0f) fSpeed += fMultiplier * fExtraSkill * 3.0f;
    fSpeed += m_pMobileActor->m_aiEffectAttributes[EFFECT_ATTRIBUTE_JUMP] * JUMP_EFFECT_SPEED;

    float fLoad = g_pWorldController->GetFloatGameSetting(GMST_fJumpEncumbranceMultiplier);
    if (m_pMobileActor->m_kEncumbrance.GetBase() != 0.0f) {
        MobileActor* pActor = m_pMobileActor;
        fLoad *= 1.0f - pActor->m_kEncumbrance.GetCurrent() / pActor->m_kEncumbrance.GetBase();
    }
    fSpeed *= g_pWorldController->GetFloatGameSetting(GMST_fJumpEncumbranceBase) + fLoad;
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)) fSpeed *= g_pWorldController->GetFloatGameSetting(GMST_fJumpRunMultiplier);
    fSpeed = (m_pMobileActor->GetFatigueTerm() * fSpeed - g_pWorldController->m_pMobManager->m_afGravity[2]) / 3.0f;

    NiPoint3 kVelocity(0.0f, 0.0f, fSpeed);
    if (m_pMobileActor->GetMovementBit(MOVEMENT_BIT_WALKING) || m_pMobileActor->GetMovementBit(MOVEMENT_BIT_RUNNING)) {
        const NiPoint3& kWalk = GetVelocity(m_pMobileActor->m_pReference->m_spSceneNode);
        FlatDirection kMove;
        kMove = NiPoint3(kWalk.x, kWalk.y, 0.0f);
        kMove.Unitize();
        kVelocity.z = fSpeed * 0.707f;
        NiPoint3 kForward(kMove.x * fSpeed, kMove.y * fSpeed, kMove.z * fSpeed);
        kMove = NiPoint3(kForward.x * 0.707f, kForward.y * 0.707f, kForward.z * 0.707f);
        kVelocity.x = kMove.x;
        kVelocity.y = kMove.y;
        kVelocity.z += kMove.z;
    }
    m_pMobileActor->SetInstantVelocity(NiPoint3::ZERO);
    m_pMobileActor->UpdateConstantVelocity(kVelocity);
    m_pMobileActor->SetJumping(true);
    m_pMobileActor->ApplyJumpFatigueCost();
}
