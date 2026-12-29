// The Light effect: a light on the target in the colour of the magic effect, a foot
// wide for each point of magnitude.
#include <typeinfo.h>
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/light_color.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/spell_effects.h>
#include <ni/NiPointLight.h>

// Whether the effect is applied once and not every frame.
#define APPLIED_ONCE ((g_auiEffectFlags[pSource->m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID] >> 12) & 1)

const float COLOR_BYTE_TO_FLOAT = 1.0f / 255.0f;
const int LIGHT_RADIUS_PER_POINT = 22;   // a foot

void SpellEffectLight(MagicSourceInstance* pSource, float fDeltaTime, MagicEffectInstance* pInstance, int iEffectIndex) {   // 0x00460ed0
    int iMagnitude = 0;
    MobileObject* pMobile = pInstance->m_pTarget->GetAttachedMobileObject();
    SpellEffectEvent(pSource, fDeltaTime, pInstance, iEffectIndex, true, APPLIED_ONCE, &iMagnitude, typeid(int),
                     NO_RESIST_ATTRIBUTE, 0);
    if (iMagnitude && pMobile) {
        float fDirection = 1.0f;
        Effect* pEffects = pSource->m_kSourceCombo.GetSourceEffects();
        MagicEffect* pEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffects[iEffectIndex].m_sEffectID);
        LightColor kColor((pEffect->m_iLightingRed & 0xFFu) * COLOR_BYTE_TO_FLOAT,
                          (pEffect->m_iLightingGreen & 0xFFu) * COLOR_BYTE_TO_FLOAT,
                          (pEffect->m_iLightingBlue & 0xFFu) * COLOR_BYTE_TO_FLOAT);
        // The original looks the flags up by the effect's place in the spell, not by its id.
        if (g_auiEffectFlags[iEffectIndex] & EFFECT_FLAG_NEGATIVE_LIGHTING) {
            fDirection = -1.0f;
            kColor = -kColor;
        }
        // The effect is wearing off: its colour comes out again.
        if (iMagnitude < 0) {
            kColor = -kColor;
            kColor.r -= fDirection;
            kColor.g -= fDirection;
            kColor.b -= fDirection;
        }
        pMobile->SetLightEffectFalloff((pMobile->m_pLightMagicEffectData ? pMobile->m_pLightMagicEffectData->m_uiRadius : 0) + iMagnitude * LIGHT_RADIUS_PER_POINT);
        pMobile->SetLightEffectColor(kColor);
        pMobile->m_uiActorFlags &= ~MOBILE_FLAG_LIT;
        if (iMagnitude < 0 && pMobile->IsActor()) {
            ((MobileActor*)pMobile)->GetActorBase()->GetInventory()->UpdateInternalLight((MobileActor*)pMobile);
        }
        if (pMobile->m_pLightMagicEffectData && pMobile->m_pLightMagicEffectData->m_spLight) {
            pMobile->m_pLightMagicEffectData->m_spLight->Update(0.0f, true, true);
        }
    }
}
