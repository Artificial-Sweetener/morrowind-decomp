// Choosing a birth sign in the birth sign menu: shows the sign's picture and what
// its abilities, spells and powers do. Function names are working names.
#include <stdio.h>
#include <string.h>
#include <game/birthsign.h>
#include <game/data_handler.h>
#include <game/iterated_list.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/ui_element_layout.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuBirthSign;                     // 0x007d2908
extern UI_ID g_idMenuBirthSign_BirthSign;           // 0x007d28b2
extern UI_ID g_idMenuBirthSign_SelectedText;        // 0x007d28c4
extern UI_ID g_idMenuBirthSign_DescriptionLayout;   // 0x007d291c
extern UI_ID g_idMenuBirthSign_Abilities;           // 0x007d28d8
extern UI_ID g_idMenuBirthSign_FavoriteText;        // 0x007d28bc
extern UI_ID g_idMenuBirthSign_MajorText;           // 0x007d29b0
extern UI_ID g_idMenuBirthSign_Spells;              // 0x007d28f0
extern char g_szTextures[];                         // 0x00775a58
extern char g_szEmptyString[];                      // 0x007c6180
extern int g_aiEffectRangeNameSettings[];           // 0x007947c8
extern int g_aiSkillNameSettings[];
extern int g_aiAttributeNameSettings[];

void __cdecl UI_SetPartSelectState1(Element* pElement, bool bPressed);   // 0x0064caa0
void __cdecl UI_SetPartSelectState4(Element* pElement, bool bPressed);   // 0x0064cb20
void __cdecl TES3_ui_updateTextSelectColorForState(Element* pElement, int iProperty, int iA, int iB,
    Element* pSource);                              // 0x0064cb60
void __cdecl UI_RefreshTextSelectColour(Element* pElement, int iA, int iB, int iC, Element* pSource);   // 0x0064ce30
bool UI_IconExistsForName(char* pcRecord);          // 0x005e2e00: leaves the path in the thread's buffer

enum {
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
    GMST_sBirthsignmenu1 = 0x1F1,
    GMST_sBirthsignmenu2 = 0x1F2,
    GMST_sfeet = 0x2BD,
    GMST_sXTimes = 0x2BE,
    GMST_sXTimesINT = 0x2BF,
    GMST_sPowers = 0x36E,
    GMST_sLevel = 0x39D,
    GMST_sLevels = 0x39E
};

#define SETTING_TEXT(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline PropertyValue PointerValue(void* pPointer) {
    PropertyValue kValue;
    kValue.m_pPointer = pPointer;
    return kValue;
}

bool __cdecl UI_SelectBirthSign(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005a9330
    // The abilities use these two the other way round: pIcon is the row and pRow its icon.
    Element* pRow;
    Element* pIcon;
    Element* pMenu = UI_FindMenu((unsigned short)g_idMenuBirthSign);
    if (pMenu && pSource) {
        pMenu->TimingUpdate();
        PropertyKey kSelected = *(PropertyKey*)&g_idMenuBirthSign_SelectedText;
        Element* pSelected = (Element*)pMenu->GetProperty(kSelected, 8, 0, 0).m_pPointer;
        if (pSelected) {
            UI_SetPartSelectState1(pSelected, false);
            TES3_ui_updateTextSelectColorForState(pSelected, 0, 0, 0, pSelected);
        }
        UI_SetPartSelectState4(pSource, false);
        UI_RefreshTextSelectColour(pSource, 0, 0, 0, pSource);
        PropertyKey kKey;
        kKey.m_id = g_idMenuBirthSign_BirthSign;
        Birthsign* pSign = (Birthsign*)pSource->GetProperty(kKey, 8, 0, 0).m_pPointer;
        pMenu->SetProperty((Property)(unsigned short)g_idMenuBirthSign_SelectedText, PointerValue(pSource), 8);

        Element* pLayout = pMenu->Get58((unsigned short)g_idMenuBirthSign_DescriptionLayout);
        if (pLayout) {
            pLayout->DestroyChildren();
            pLayout->m_iPaddingAllSides = 4;
            char* pcText = g_kThreadSafeStringBuffer.Get();
            sprintf(pcText, "%s\\", g_szTextures);
            strcat(pcText, pSign->GetTexturePath());
            Element* pPicture = pLayout->CreateImage(UI_PROPERTY_NULL, pcText, false);
            pPicture->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(256), 1);
            pPicture->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(128), 1);
            pPicture->SetProperty(UI_PROPERTY_SCALE, IntegerValue(UI_PROPERTY_TRUE), 0x10);

            pLayout = pMenu->Get58((unsigned short)g_idMenuBirthSign_Abilities);
            pLayout->DestroyChildren();
            if (pSign) {
                IteratedList* pSpells;

                int iAbilities = 0;
                pSpells = &pSign->m_kSpells.m_kList;
                sprintf(pcText, "%s", g_szEmptyString);
                for (IteratedList::Node* p = pSpells->GetFirst(); p; p = pSpells->GetNext()) {
                    Spell* pSpell = (Spell*)p->m_pData;
                    if (pSpell->m_cCastType == SPELL_CAST_ABILITY) {
                        if (!iAbilities) {
                            Element* pTitle = pLayout->CreateLabel(UI_PROPERTY_NULL,
                                SETTING_TEXT(GMST_sBirthsignmenu1), false, false);
                            pTitle->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
                            pTitle->SetText(SETTING_TEXT(GMST_sBirthsignmenu1));
                        }
                        iAbilities++;
                        sprintf(pcText, "%s", pSpell->GetName());
                        Element* pLabel = pLayout->CreateLabel((unsigned short)g_idMenuBirthSign_FavoriteText, pcText,
                            false, false);
                        pLabel->SetProperty((Property)(unsigned short)g_idMenuBirthSign_Spells, PointerValue(pSpell), 8);
                        Effect* pEffect = pSpell->m_akEffects;
                        for (int i = 0; i < 8; i++, pEffect++) {
                            if (pEffect->m_sEffectID == -1) continue;
                            MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
                            pIcon = pLayout->CreateBlock(UI_RegisterID("effect"), false);
                            pIcon->SetAutoWidth(true);
                            pIcon->SetAutoHeight(true);
                            pIcon->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
                            if (UI_IconExistsForName((char*)pMagic)) {
                                pRow = pIcon->CreateImage(UI_RegisterID("image"), pcText, false);
                                pRow->SetWidth(16);
                                pRow->SetHeight(16);
                                pRow->m_iBorderRight = 5;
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
                                sprintf(pcText, SETTING_TEXT(g_aiMagicEffectNameSettings[pEffect->m_sEffectID]));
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
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfootarea));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfeet));
                                    break;
                                case EFFECT_COMMAND_CREATURE:
                                case EFFECT_COMMAND_HUMANOID:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevel));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevels));
                                    break;
                                default:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                                    break;
                                }
                            }

                            if (pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                                if (!(g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_NO_DURATION) && pEffect->m_iDuration
                                    && pEffect->m_iDuration > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sfor), pEffect->m_iDuration,
                                        SETTING_TEXT(GMST_sseconds));
                                if (pEffect->m_iRadius > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sin), pEffect->m_iRadius,
                                        SETTING_TEXT(GMST_sfootarea));
                                sprintf(pcText, "%s %s %s", pcText, SETTING_TEXT(GMST_sonword),
                                    SETTING_TEXT(g_aiEffectRangeNameSettings[pEffect->m_cRangeType]));
                                pIcon->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            } else {
                                pIcon->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            }
                        }
                    }
                }

                int iSpells = 0;
                pSpells = &pSign->m_kSpells.m_kList;
                sprintf(pcText, "%s", g_szEmptyString);
                for (p = pSpells->GetFirst(); p; p = pSpells->GetNext()) {
                    Spell* pSpell = (Spell*)p->m_pData;
                    if (pSpell->m_cCastType == SPELL_CAST_SPELL) {
                        if (!iSpells) {
                            Element* pTitle = pLayout->CreateLabel(UI_PROPERTY_NULL,
                                SETTING_TEXT(GMST_sBirthsignmenu2), false, false);
                            pTitle->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
                        }
                        iSpells++;
                        sprintf(pcText, "%s", pSpell->GetName());
                        Element* pLabel = pLayout->CreateLabel((unsigned short)g_idMenuBirthSign_MajorText, pcText, false, false);
                        pLabel->SetProperty((Property)(unsigned short)g_idMenuBirthSign_Spells, PointerValue(pSpell), 8);
                        Effect* pEffect = pSpell->m_akEffects;
                        for (int i = 0; i < 8; i++, pEffect++) {
                            if (pEffect->m_sEffectID == -1) continue;
                            MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
                            pRow = pLayout->CreateBlock(UI_RegisterID("effect"), false);
                            pRow->SetAutoWidth(true);
                            pRow->SetAutoHeight(true);
                            pRow->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
                            if (UI_IconExistsForName((char*)pMagic)) {
                                pIcon = pRow->CreateImage(UI_RegisterID("image"), pcText, false);
                                pIcon->SetWidth(16);
                                pIcon->SetHeight(16);
                                pIcon->m_iBorderRight = 5;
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
                                sprintf(pcText, SETTING_TEXT(g_aiMagicEffectNameSettings[pEffect->m_sEffectID]));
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
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfootarea));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfeet));
                                    break;
                                case EFFECT_COMMAND_CREATURE:
                                case EFFECT_COMMAND_HUMANOID:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevel));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevels));
                                    break;
                                default:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                                    break;
                                }
                            }

                            if (pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                                if (!(g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_NO_DURATION) && pEffect->m_iDuration
                                    && pEffect->m_iDuration > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sfor), pEffect->m_iDuration,
                                        SETTING_TEXT(GMST_sseconds));
                                if (pEffect->m_iRadius > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sin), pEffect->m_iRadius,
                                        SETTING_TEXT(GMST_sfootarea));
                                sprintf(pcText, "%s %s %s", pcText, SETTING_TEXT(GMST_sonword),
                                    SETTING_TEXT(g_aiEffectRangeNameSettings[pEffect->m_cRangeType]));
                                pRow->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            } else {
                                pRow->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            }
                        }
                    }
                }

                int iPowers = 0;
                pSpells = &pSign->m_kSpells.m_kList;
                sprintf(pcText, "%s", g_szEmptyString);
                for (p = pSpells->GetFirst(); p; p = pSpells->GetNext()) {
                    Spell* pSpell = (Spell*)p->m_pData;
                    if (pSpell->m_cCastType == SPELL_CAST_POWER) {
                        if (!iPowers) {
                            Element* pTitle = pLayout->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sPowers), false, false);
                            pTitle->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
                        }
                        iPowers++;
                        sprintf(pcText, "%s", pSpell->GetName());
                        Element* pLabel = pLayout->CreateLabel((unsigned short)g_idMenuBirthSign_MajorText, pcText, false, false);
                        pLabel->SetProperty((Property)(unsigned short)g_idMenuBirthSign_Spells, PointerValue(pSpell), 8);
                        Effect* pEffect = pSpell->m_akEffects;
                        for (int i = 0; i < 8; i++, pEffect++) {
                            if (pEffect->m_sEffectID == -1) continue;
                            MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
                            pRow = pLayout->CreateBlock(UI_RegisterID("effect"), false);
                            pRow->SetAutoWidth(true);
                            pRow->SetAutoHeight(true);
                            pRow->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
                            if (UI_IconExistsForName((char*)pMagic)) {
                                pIcon = pRow->CreateImage(UI_RegisterID("image"), pcText, false);
                                pIcon->SetWidth(16);
                                pIcon->SetHeight(16);
                                pIcon->m_iBorderRight = 5;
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
                                sprintf(pcText, SETTING_TEXT(g_aiMagicEffectNameSettings[pEffect->m_sEffectID]));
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
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfootarea));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfeet));
                                    break;
                                case EFFECT_COMMAND_CREATURE:
                                case EFFECT_COMMAND_HUMANOID:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevel));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevels));
                                    break;
                                default:
                                    if (pEffect->m_iMagnitudeMax == 1)
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                                    else
                                        sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                                    break;
                                }
                            }

                            if (pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                                if (!(g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_NO_DURATION) && pEffect->m_iDuration
                                    && pEffect->m_iDuration > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sfor), pEffect->m_iDuration,
                                        SETTING_TEXT(GMST_sseconds));
                                if (pEffect->m_iRadius > 1)
                                    sprintf(pcText, "%s %s %d %s", pcText, SETTING_TEXT(GMST_sin), pEffect->m_iRadius,
                                        SETTING_TEXT(GMST_sfootarea));
                                sprintf(pcText, "%s %s %s", pcText, SETTING_TEXT(GMST_sonword),
                                    SETTING_TEXT(g_aiEffectRangeNameSettings[pEffect->m_cRangeType]));
                                pRow->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            } else {
                                pRow->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            }
                        }
                    }
                }
            }
            g_pWorldController->GetMobilePlayer()->m_pBirthsign = pSign;
        }
        pMenu->PerformLayout(1);
    }
    return true;
}
