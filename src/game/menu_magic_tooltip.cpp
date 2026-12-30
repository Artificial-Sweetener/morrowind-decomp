// The magic menu's spell tooltip, including the school and each effect's range.
#include <float.h>
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/data_handler.h>
#include <game/magic_effect.h>
#include <game/magic.h>
#include <game/mobile.h>
#include <game/statistic.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_main;
extern UI_ID g_idMenuMagic_Spell;
extern int g_aiSchoolSkills[];
extern int g_aiSchoolNameSettings[];        // 0x00794788
extern int g_aiSkillNameSettings[];
extern int g_aiAttributeNameSettings[];
extern int g_aiEffectRangeNameSettings[];

Element* CreateTooltipMenu(UI_ID id);
void UI_SizeHelpMenu(int iWidth);

enum SpellTooltipEffect {
    EFFECT_WEAKNESS_TO_FIRE = 28,
    EFFECT_WEAKNESS_TO_FROST = 29,
    EFFECT_WEAKNESS_TO_SHOCK = 30,
    EFFECT_WEAKNESS_TO_MAGICKA = 31,
    EFFECT_WEAKNESS_TO_COMMON_DISEASE = 32,
    EFFECT_WEAKNESS_TO_BLIGHT_DISEASE = 33,
    EFFECT_WEAKNESS_TO_CORPRUS = 34,
    EFFECT_WEAKNESS_TO_POISON = 35,
    EFFECT_WEAKNESS_TO_NORMAL_WEAPONS = 36,
    EFFECT_CHAMELEON = 40,
    EFFECT_BLIND = 47,
    EFFECT_DISPEL = 57,
    EFFECT_TELEKINESIS = 59,
    EFFECT_DETECT_ANIMAL = 64,
    EFFECT_DETECT_ENCHANTMENT = 65,
    EFFECT_DETECT_KEY = 66,
    EFFECT_REFLECT = 68,
    EFFECT_FORTIFY_MAGICKA_MULTIPLIER = 84,
    EFFECT_RESIST_FIRE = 90,
    EFFECT_RESIST_FROST = 91,
    EFFECT_RESIST_SHOCK = 92,
    EFFECT_RESIST_MAGICKA = 93,
    EFFECT_RESIST_COMMON_DISEASE = 94,
    EFFECT_RESIST_BLIGHT_DISEASE = 95,
    EFFECT_RESIST_CORPRUS = 96,
    EFFECT_RESIST_POISON = 97,
    EFFECT_RESIST_NORMAL_WEAPONS = 98,
    EFFECT_RESIST_PARALYSIS = 99,
    EFFECT_COMMAND_CREATURE = 118,
    EFFECT_COMMAND_HUMANOID = 119
};

enum {
    GMST_sfeet = 0x2BD,
    GMST_sXTimes = 0x2BE,
    GMST_sXTimesINT = 0x2BF,
    GMST_sLevel = 0x39D,
    GMST_sLevels = 0x39E,
    GMST_sSchool = 0x3A3
};

#define SETTING_TEXT(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline bool AlwaysSucceeds(Spell* pSpell) {
    return (pSpell->m_usSpellFlags >> 2) & 1;
}

static inline void SetFixedWidth(Element* pElement, int iWidth) {
    if (pElement->m_iMaxWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iWidth;
}

static inline int ResolveEffectIcon(MagicEffect* pMagic) {
    bool bEmpty = false;
    if (!strlen(pMagic->m_szIcon)) bEmpty = true;
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    sprintf(pcPath, "%s\\%s", "Icons", pMagic->m_szIcon);
    if (!ResolveAssetPath(pcPath, 0) || bEmpty) {
        sprintf(pcPath, "%s\\Default Icon.tga", "Icons");
        return ResolveAssetPath(pcPath, 0);
    }
    return 1;
}

bool UI_ShowMagicTooltip(Element*, int, int, int, Element* pChild) {   // 0x005e45c0
    Element* pMenu = CreateTooltipMenu(UI_ID_HELP_MENU);
    Element* pHelp = pMenu->Get58(g_idPartHelpMenu_main);
    UI_SizeHelpMenu(g_pWorldController->m_iViewWidth);
    PropertyKey kKey = *(PropertyKey*)&g_idMenuMagic_Spell;
    Spell* pSpell = (Spell*)pChild->GetProperty(kKey, 8, 0, 0).m_pPointer;
    if (!pSpell) return false;

    const char* pcName = pSpell->GetName();
    Element* pName = pHelp->CreateLabel(UI_RegisterID("helptext"), pcName, false, false);
    pName->SetText(pSpell->GetName());
    pName->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);

    char* pcText = g_kThreadSafeStringBuffer.Get();
    Element* pList = pHelp->CreateBlock(UI_RegisterID("effect"), false);
    PropertyValue kValue;
    kValue.m_iInteger = UI_PROPERTY_LEFT;
    pList->SetProperty(UI_PROPERTY_JUSTIFY, kValue, 0x10);
    pList->SetAutoWidth(true);
    pList->SetAutoHeight(true);
    kValue.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pList->SetProperty(UI_PROPERTY_FLOW, kValue, 0x10);
    kValue.m_iInteger = 4;
    pList->SetProperty(UI_PROPERTY_BORDER, kValue, 1);

    // The school and effect blocks use the same row pointer.
    Element* pRow;
    if (pSpell->m_cCastType == SPELL_CAST_SPELL && !AlwaysSucceeds(pSpell)) {
        // The lowest margin determines which school the spell uses.
        MagicEffect* pLowest = 0;
        float fLowest = FLT_MAX;
        Effect* pEffect = pSpell->m_akEffects;
        for (int i = 8; i; i--, pEffect++) {
            if (pEffect->m_sEffectID != -1) {
                MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
                int iSchool = pMagic->m_iSchool;
                float fSkill = g_pWorldController->GetMobilePlayer()->GetSkillStatistic(
                    g_aiSchoolSkills[iSchool])->GetCurrent();
                float fMargin = 2.0f * fSkill - Effect::CalculateCost(pEffect);
                if (fMargin < fLowest) {
                    fLowest = fMargin;
                    pLowest = pMagic;
                }
            }
        }

        sprintf(pcText, "%s:  %s", SETTING_TEXT(GMST_sSchool), SETTING_TEXT(g_aiSchoolNameSettings[pLowest->m_iSchool]));
        pRow = pList->CreateBlock(UI_PROPERTY_NULL, false);
        pRow->SetAutoWidth(true);
        pRow->SetAutoHeight(true);
        pRow->m_iBorderAllSides = 4;
        pRow->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    }

    Effect* pEffect = pSpell->m_akEffects;
    for (int i = 8; i; i--, pEffect++) {
        if (pEffect->m_sEffectID == -1) continue;
        MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
        pRow = pList->CreateBlock(UI_RegisterID("effect"), false);
        pRow->SetAutoWidth(true);
        pRow->SetAutoHeight(true);
        pRow->m_iBorderAllSides = 4;
        kValue.m_iInteger = UI_PROPERTY_LEFT_TO_RIGHT;
        pRow->SetProperty(UI_PROPERTY_FLOW, kValue, 0x10);

        // ResolveEffectIcon formats the path in the same thread buffer as pcText.
        if (ResolveEffectIcon(pMagic)) {
            Element* pIconBlock = pRow->CreateBlock(UI_PROPERTY_NULL, false);
            SetFixedWidth(pIconBlock, 20);
            pIconBlock->SetWidth(20);
            pIconBlock->SetAutoHeight(true);
            pIconBlock->m_iBorderRight = 10;
            Element* pIcon = pIconBlock->CreateImage(UI_RegisterID("image"), pcText, false);
            pIcon->SetWidth(16);
            pIcon->SetHeight(16);
        }

        if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_TARGET_SKILL) {
            int iName = g_aiMagicEffectNameSettings[pEffect->m_sEffectID];
            if (iName == GMST_sEffectFortifySkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sFortify),
                    SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectDrainSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDrain),
                    SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectDamageSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDamage),
                    SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectRestoreSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sRestore),
                    SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            } else if (iName == GMST_sEffectAbsorbSkill) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sAbsorb),
                    SETTING_TEXT(g_aiSkillNameSettings[pEffect->m_cSkillID]));
            }
        } else if (g_auiEffectFlags[pEffect->m_sEffectID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
            int iName = g_aiMagicEffectNameSettings[pEffect->m_sEffectID];
            if (iName == GMST_sEffectDrainAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDrain),
                    SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectDamageAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sDamage),
                    SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectRestoreAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sRestore),
                    SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectFortifyAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sFortify),
                    SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            } else if (iName == GMST_sEffectAbsorbAttribute) {
                sprintf(pcText, "%s %s", SETTING_TEXT(GMST_sAbsorb),
                    SETTING_TEXT(g_aiAttributeNameSettings[pEffect->m_cAttributeID]));
            }
        } else {
            sprintf(pcText, "%s", SETTING_TEXT(g_aiMagicEffectNameSettings[pEffect->m_sEffectID]));
        }

        if (pMagic->m_iID == EFFECT_FORTIFY_MAGICKA_MULTIPLIER) {
            float fMin = 0.0f;
            float fMax = 0.0f;
            if (pEffect->m_iMagnitudeMin) fMin = pEffect->m_iMagnitudeMin * 0.1f;
            if (pEffect->m_iMagnitudeMax) fMax = pEffect->m_iMagnitudeMax * 0.1f;
            if (fMax != 0.0f && !(fMin > fMax ? fMin - fMax < 0.001f : fMax - fMin < 0.001f)) {
                sprintf(pcText, "%s %.1f%s %s %.1f%s", pcText, fMin, SETTING_TEXT(GMST_sXTimes),
                    SETTING_TEXT(GMST_sTo), fMax, SETTING_TEXT(GMST_sXTimesINT));
            } else if (fMin != 0.0f) {
                sprintf(pcText, "%s %.1f%s", pcText, fMin, SETTING_TEXT(GMST_sXTimesINT));
            }
        } else if (!(g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_NO_MAGNITUDE)) {
            if (pEffect->m_iMagnitudeMax && pEffect->m_iMagnitudeMin != pEffect->m_iMagnitudeMax) {
                sprintf(pcText, "%s %d %s %d", pcText, pEffect->m_iMagnitudeMin,
                    SETTING_TEXT(GMST_sTo), pEffect->m_iMagnitudeMax);
            } else if (pEffect->m_iMagnitudeMin) {
                sprintf(pcText, "%s %d", pcText, pEffect->m_iMagnitudeMin);
            }
            switch (pMagic->m_iID) {
            case EFFECT_WEAKNESS_TO_FIRE:
            case EFFECT_WEAKNESS_TO_FROST:
            case EFFECT_WEAKNESS_TO_SHOCK:
            case EFFECT_WEAKNESS_TO_MAGICKA:
            case EFFECT_WEAKNESS_TO_COMMON_DISEASE:
            case EFFECT_WEAKNESS_TO_BLIGHT_DISEASE:
            case EFFECT_WEAKNESS_TO_CORPRUS:
            case EFFECT_WEAKNESS_TO_POISON:
            case EFFECT_WEAKNESS_TO_NORMAL_WEAPONS:
            case EFFECT_CHAMELEON:
            case EFFECT_BLIND:
            case EFFECT_DISPEL:
            case EFFECT_REFLECT:
            case EFFECT_RESIST_FIRE:
            case EFFECT_RESIST_FROST:
            case EFFECT_RESIST_SHOCK:
            case EFFECT_RESIST_MAGICKA:
            case EFFECT_RESIST_COMMON_DISEASE:
            case EFFECT_RESIST_BLIGHT_DISEASE:
            case EFFECT_RESIST_CORPRUS:
            case EFFECT_RESIST_POISON:
            case EFFECT_RESIST_NORMAL_WEAPONS:
            case EFFECT_RESIST_PARALYSIS:
                sprintf(pcText, "%s%s", pcText, SETTING_TEXT(GMST_spercent));
                break;
            case EFFECT_TELEKINESIS:
            case EFFECT_DETECT_ANIMAL:
            case EFFECT_DETECT_ENCHANTMENT:
            case EFFECT_DETECT_KEY:
                if (pEffect->m_iMagnitudeMax == 1) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfootarea));
                else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfeet));
                break;
            case EFFECT_COMMAND_CREATURE:
            case EFFECT_COMMAND_HUMANOID:
                if (pEffect->m_iMagnitudeMax == 1) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevel));
                else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevels));
                break;
            default:
                if (pEffect->m_iMagnitudeMax == 1) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                break;
            }
        }

        if (!(g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_NO_DURATION) && pEffect->m_iDuration && pEffect->m_iDuration > 1)
            sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sfor), pEffect->m_iDuration, SETTING_TEXT(GMST_sseconds));
        if (pEffect->m_iRadius)
            sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sin), pEffect->m_iRadius, SETTING_TEXT(GMST_sfootarea));
        sprintf(pcText, "%s %s %s", pcText, SETTING_TEXT(GMST_sonword), SETTING_TEXT(g_aiEffectRangeNameSettings[pEffect->m_cRangeType]));

        Element* pText = pRow->CreateBlock(UI_PROPERTY_NULL, false);
        SetFixedWidth(pText, 407);
        pText->SetWidth(407);
        pText->m_iBorderTop = 2;
        pText->SetAutoHeight(true);
        kValue.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
        pText->SetProperty(UI_PROPERTY_FLOW, kValue, 0x10);
        pText->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    }
    UI_ExpireHelpMenu();
    return true;
}
