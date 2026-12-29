// TES3::Enchantment: the effects as text.
#include <stdio.h>
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern int g_aiAttributeNameSettings[];     // 0x00794410
extern int g_aiSkillNameSettings[];         // 0x00794430
extern int g_aiEffectRangeNameSettings[];   // 0x007947c8

const int EFFECT_ID_INVISIBILITY = 39;
const int EFFECT_ID_CHAMELEON = 40;
const int EFFECT_ID_BLIND = 47;
const int EFFECT_ID_FORTIFY_MAXIMUM_MAGICKA = 84;

#define SETTING_TEXT(iSetting) g_pWorldController->GetGameSettingValue(iSetting)

// Each effect starts the text again, so only the last one is described.
char* Enchantment::DescribeEffects() {   // 0x004ab5b0
    char* pcText = g_kThreadSafeStringBuffer.Get();
    Effect* pEffect = m_akEffects;
    for (int i = 0; i < 8; i++, pEffect++) {
        if (pEffect->m_sEffectID == -1) continue;
        MagicEffect* pMagicEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
        if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_TARGET_SKILL) {
            int iName = g_aiMagicEffectNameSettings[pEffect->m_sEffectID];
            if (iName == GMST_sEffectFortifySkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sFortify), SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectDrainSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDrain), SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectDamageSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDamage), SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectRestoreSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sRestore), SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectAbsorbSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sAbsorb), SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            }
        } else if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
            int iName = g_aiMagicEffectNameSettings[pEffect->m_sEffectID];
            if (iName == GMST_sEffectDrainAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDrain), SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectDamageAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDamage), SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectRestoreAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sRestore), SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectFortifyAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sFortify), SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectAbsorbAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sAbsorb), SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            }
        } else {
            sprintf(pcText, "%s", SETTING_TEXT(g_aiMagicEffectNameSettings[pEffect->m_sEffectID]));
        }
        if (pMagicEffect->m_iID == EFFECT_ID_FORTIFY_MAXIMUM_MAGICKA) {
            float fMin = 0.0f;
            float fMax = 0.0f;
            if (pEffect->m_iMagnitudeMin) fMin = pEffect->m_iMagnitudeMin * 0.1f;
            // The upper bound shows the lower one again.
            if (pEffect->m_iMagnitudeMax && pEffect->m_iMagnitudeMin != pEffect->m_iMagnitudeMax) {
                fMax = pEffect->m_iMagnitudeMin * 0.1f;
            }
            if (fMin != 0.0f) sprintf(pcText, "%s %.2f", pcText, fMin);
            if (fMax != 0.0f) sprintf(pcText, "%s %s %.2f", pcText, "to", fMax);
            sprintf(pcText, "%s %s", pcText, " times intellegence");
        } else if (!(g_auiEffectFlags[pMagicEffect->m_iID] & EFFECT_FLAG_NO_MAGNITUDE)) {
            if (pEffect->m_iMagnitudeMin) sprintf(pcText, "%s %d", pcText, pEffect->m_iMagnitudeMin);
            if (pEffect->m_iMagnitudeMax && pEffect->m_iMagnitudeMax != pEffect->m_iMagnitudeMin) {
                sprintf(pcText, "%s %s %d", pcText, SETTING_TEXT(GMST_sTo), pEffect->m_iMagnitudeMax);
            }
            if (pMagicEffect->m_iID != EFFECT_ID_INVISIBILITY && pMagicEffect->m_iID != EFFECT_ID_CHAMELEON && pMagicEffect->m_iID != EFFECT_ID_BLIND) {
                if (pEffect->m_iMagnitudeMax == 1) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
            } else {
                sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spercent));
            }
        }
        if (!(g_auiEffectFlags[pMagicEffect->m_iID] & EFFECT_FLAG_NO_DURATION) && pEffect->m_iDuration && pEffect->m_iDuration > 1) {
            sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sfor), pEffect->m_iDuration, SETTING_TEXT(GMST_sseconds));
        }
        if (pEffect->m_iRadius) {
            sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sin), pEffect->m_iRadius, SETTING_TEXT(GMST_sfootarea));
        }
        sprintf(pcText, "%s %s %s", pcText, SETTING_TEXT(GMST_sonword), SETTING_TEXT(g_aiEffectRangeNameSettings[pEffect->m_cRangeType]));
    }
    sprintf(pcText, "%s %s", pcText, "<br>");
    return pcText;
}
