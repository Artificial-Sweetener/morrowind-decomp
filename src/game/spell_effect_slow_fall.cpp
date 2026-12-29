// The Slow Fall effect.
#include <typeinfo.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/spell_effects.h>
#include <game/world_controller.h>

// Whether the effect is applied once and not every frame.
#define APPLIED_ONCE ((g_auiEffectFlags[pSource->m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID] >> 12) & 1)

// Its reference's height, read as a float.
static inline float GetPositionZ(Reference* pReference) { return pReference->m_kPosition.z; }

// Two points of magnitude slow a fall to a stop. The actor's
// speed is set anew in every frame, and the fall is measured from where it is now, so
// that landing does no damage.
void SpellEffectSlowFall(MagicSourceInstance* pSource, float fDeltaTime, MagicEffectInstance* pInstance, int iEffectIndex) {   // 0x0045f840
    int iMagnitude = 0;
    if (SpellEffectEvent(pSource, fDeltaTime, pInstance, iEffectIndex, true, APPLIED_ONCE, &iMagnitude, typeid(int), NO_RESIST_ATTRIBUTE, 0)) {
        pInstance->m_fCumulativeMagnitude = iMagnitude * 0.01f;
    }
    MobileActor* pMobile = (MobileActor*)pInstance->m_pTarget->GetAttachedMobileObject();
    if (pMobile) {
        NiPoint3 kVelocity;
        kVelocity = *(NiPoint3*)pMobile->m_afVelocity;
        if (kVelocity.z < 0.0f) {
            float fDelta = g_pWorldController->m_fDeltaTime;
            const float* pfGravity = g_pWorldController->m_pMobManager->m_afGravity;
            // Assigned after its declaration: VC6 then adds the two in the original's order.
            NiPoint3 kFall;
            kFall = NiPoint3(pfGravity[0] * fDelta, pfGravity[1] * fDelta, pfGravity[2] * fDelta);
            kVelocity.x += kFall.x;
            kVelocity.y += kFall.y;
            kVelocity.z += kFall.z;
            if (kVelocity.z < 0.0f) kVelocity.z *= 1.0f - pInstance->m_fCumulativeMagnitude * 0.5f;
        }
        if (pMobile->GetMovementBit(MOVEMENT_BIT_FALLING)) {
            float fScale = 1.0f - pInstance->m_fCumulativeMagnitude * 0.5f;
            kVelocity.x *= fScale;
            kVelocity.y *= fScale;
        }
        pMobile->SetConstantVelocity(kVelocity);
        pMobile->m_uiActorFlags |= MOBILE_FLAG_KEEPS_VELOCITY;
        pMobile->m_fLastGroundZ = GetPositionZ(pMobile->m_pReference);
    }
}
