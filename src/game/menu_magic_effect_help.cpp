// Help for an active effect icon. Each contributing source can add a line.
#include <stdio.h>
#include <string.h>
#include <game/alchemy.h>
#include <game/asset_files.h>
#include <game/iterated_list.h>
#include <game/magic_effect.h>
#include <game/magic_instance.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_main;
extern UI_ID g_idMagicMenu_Icons;                 // 0x007d433c
extern int g_aiSkillNameSettings[];
extern int g_aiAttributeNameSettings[];

Element* CreateTooltipMenu(UI_ID id);

struct IconSource {
    MagicSourceInstance* m_pSource;    // +0x00
    BaseObject* m_pItem;               // +0x04
    int m_iUnknown08;                  // +0x08
    int m_iDuration;                   // +0x0C
};
MW_ASSERT_SIZE(IconSource, 0x10);

struct EffectIcon {
    MagicEffect* m_pEffect;            // +0x00
    IteratedList m_kSources;           // +0x04
    MagicSourceInstance* m_pFadeSource; // +0x18
    Element* m_pMenuIcon;              // +0x1C
    Element* m_pHudIcon;               // +0x20
    int m_iDuration;                   // +0x24
    bool m_bAbility;                   // +0x28
};
MW_ASSERT_SIZE(EffectIcon, 0x2C);
MW_ASSERT_OFFSET(EffectIcon, m_pFadeSource, 0x18);
MW_ASSERT_OFFSET(EffectIcon, m_bAbility, 0x28);

static inline BaseObject* GetDisplayObject(const IconSource* pEntry) {
    BaseObject* pObject = pEntry->m_pItem;
    if (!pObject) pObject = pEntry->m_pSource->m_kSourceCombo.m_pGeneric;
    return pObject;
}

enum EffectTooltipID {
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
    GMST_sXTimesINT = 0x2BF,
    GMST_sLevel = 0x39D,
    GMST_sLevels = 0x39E
};

#define SETTING_TEXT(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

template<class T>
static inline const Effect& GetSlot(const T* pRecord, int i) {
    const Effect& rkSlot = pRecord->m_akEffects[i];
    return rkSlot;
}

// The item test goes through a conditional accessor. VC6 then shares the zero for
// the enchantment and spell initializers and emits the slot strides separately.
static inline BaseObject* GetItem(const IconSource& rkEntry) {
    if (!rkEntry.m_pItem) return NULL;
    return rkEntry.m_pItem;
}

// For targeted effects, keep the virtual call in each branch. VC6 merges the calls
// with a different register assignment when it selects an object pointer first.
static inline const char* GetDisplayName(const IconSource* pEntry) {
    if (pEntry->m_pItem) return pEntry->m_pItem->GetName();
    return pEntry->m_pSource->m_kSourceCombo.m_pGeneric->GetName();
}

static inline void AppendMagnitude(char* pcText, EffectIcon* pIcon, MagicSourceInstance* pSource, int i) {
    int iID = pIcon->m_pEffect->m_iID;
    if (iID == EFFECT_FORTIFY_MAGICKA_MULTIPLIER) {
        float fMagnitude = pSource->GetMagnitudeForIndex(i) * 0.1f;
        sprintf(pcText, "%s %.1f%s", pcText, fMagnitude, SETTING_TEXT(GMST_sXTimesINT));
    } else if (!(g_auiEffectFlags[iID] & EFFECT_FLAG_NO_MAGNITUDE)) {
        sprintf(pcText, "%s%s %d", pcText, ":", pSource->GetMagnitudeForIndex(i));
        switch (pIcon->m_pEffect->m_iID) {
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
            if ((float)pSource->GetMagnitudeForIndex(i) == 1.0f) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfootarea));
            else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sfeet));
            break;
        case EFFECT_COMMAND_CREATURE:
        case EFFECT_COMMAND_HUMANOID:
            if ((float)pSource->GetMagnitudeForIndex(i) == 1.0f) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevel));
            else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_sLevels));
            break;
        default:
            if ((float)pSource->GetMagnitudeForIndex(i) == 1.0f) sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
            else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
            break;
        }
    }
}

// Targeted effects have source-specific spacing and parentheses. Keep the record and
// slot index visible at each lookup. The last skill and the attributes use direct
// indexing so VC6 retains the record-relative offsets in those paths.
#define APPEND_TARGET(pcText, pIcon, record, index, skillFmt, drainFmt, damageOpen) do { \
    unsigned int uiFlags = g_auiEffectFlags[pIcon->m_pEffect->m_iID]; \
    if (uiFlags & EFFECT_FLAG_TARGET_SKILL) { \
        int iName = g_aiMagicEffectNameSettings[GetSlot(record, index).m_sEffectID]; \
        if (iName == GMST_sEffectFortifySkill) \
            sprintf(pcText, skillFmt, pcText, " (", SETTING_TEXT(g_aiSkillNameSettings[GetSlot(record, index).m_cSkillID]), ")"); \
        else if (iName == GMST_sEffectDrainSkill) \
            sprintf(pcText, drainFmt, pcText, " (", SETTING_TEXT(g_aiSkillNameSettings[GetSlot(record, index).m_cSkillID]), ")"); \
        else if (iName == GMST_sEffectDamageSkill) \
            sprintf(pcText, skillFmt, pcText, " (", SETTING_TEXT(g_aiSkillNameSettings[GetSlot(record, index).m_cSkillID]), ")"); \
        else if (iName == GMST_sEffectRestoreSkill) \
            sprintf(pcText, skillFmt, pcText, " (", SETTING_TEXT(g_aiSkillNameSettings[GetSlot(record, index).m_cSkillID]), ")"); \
        else if (iName == GMST_sEffectAbsorbSkill) \
            sprintf(pcText, skillFmt, pcText, " (", SETTING_TEXT(g_aiSkillNameSettings[(record)->m_akEffects[index].m_cSkillID]), ")"); \
    } else if (uiFlags & EFFECT_FLAG_TARGET_ATTRIBUTE) { \
        int iName = g_aiMagicEffectNameSettings[GetSlot(record, index).m_sEffectID]; \
        if (iName == GMST_sEffectDrainAttribute) \
            sprintf(pcText, "%s%s%s%s", pcText, " (", SETTING_TEXT(g_aiAttributeNameSettings[(record)->m_akEffects[index].m_cAttributeID]), ")"); \
        else if (iName == GMST_sEffectDamageAttribute) \
            sprintf(pcText, "%s%s%s%s", pcText, damageOpen, SETTING_TEXT(g_aiAttributeNameSettings[(record)->m_akEffects[index].m_cAttributeID]), ")"); \
        else if (iName == GMST_sEffectRestoreAttribute) \
            sprintf(pcText, "%s%s%s%s", pcText, " (", SETTING_TEXT(g_aiAttributeNameSettings[(record)->m_akEffects[index].m_cAttributeID]), ")"); \
        else if (iName == GMST_sEffectFortifyAttribute) \
            sprintf(pcText, "%s%s%s%s", pcText, " (", SETTING_TEXT(g_aiAttributeNameSettings[(record)->m_akEffects[index].m_cAttributeID]), ")"); \
        else if (iName == GMST_sEffectAbsorbAttribute) \
            sprintf(pcText, "%s%s%s%s", pcText, " (", SETTING_TEXT(g_aiAttributeNameSettings[(record)->m_akEffects[index].m_cAttributeID]), ")"); \
    } \
} while (false)

// 0x005e4fc0
bool UI_ShowMagicEffectHelp(Element*, int, int, int, Element* pChild) {
    Element* pMenu = CreateTooltipMenu(UI_ID_HELP_MENU);
    Element* pHelp = pMenu->Get58(g_idPartHelpMenu_main);
    PropertyKey kKey = *(PropertyKey*)&g_idMagicMenu_Icons;
    EffectIcon* pIcon = (EffectIcon*)pChild->GetProperty(kKey, 8, 0, 0).m_pPointer;
    Element* pHeader = pHelp->CreateBlock(UI_RegisterID("effect"), false);
    pHeader->SetAutoWidth(true);
    pHeader->SetAutoHeight(true);
    PropertyValue kValue;
    kValue.m_iInteger = 0;
    pHeader->SetProperty(UI_PROPERTY_BORDER, kValue, 1);

    char* pcText = g_kThreadSafeStringBuffer.Get();
    const char* pcIcon = pIcon->m_pEffect->m_szIcon;
    bool bEmpty = false;
    if (!strlen(pIcon->m_pEffect->m_szIcon)) bEmpty = true;
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    sprintf(pcPath, "%s\\%s", "Icons", pcIcon);
    if (!ResolveAssetPath(pcPath, 0) || bEmpty) {
        sprintf(pcPath, "%s\\Default Icon.tga", "Icons");
        if (!ResolveAssetPath(pcPath, 0)) goto noIcon;
    }
    {
        Element* pImage = pHeader->CreateImage(UI_RegisterID("image"), pcText, false);
        pImage->SetWidth(16);
        pImage->SetHeight(16);
        kValue.m_iInteger = 10;
        pImage->SetProperty(UI_PROPERTY_BORDER_RIGHT, kValue, 1);
    }
noIcon:
    int iID = pIcon->m_pEffect->m_iID;
    Element* pTitle = pHeader->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(g_aiMagicEffectNameSettings[iID]), false, false);
    pTitle->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);

    int i;
    MagicSourceInstance* pPrevious = 0;
    IteratedList* pSources = &pIcon->m_kSources;
    for (IteratedList::Node* p = pSources->GetFirst(); p; p = pSources->GetNext()) {
        IconSource* pEntry = (IconSource*)p->m_pData;
        MagicSourceInstance* pSource = pEntry->m_pSource;
        bool bAdded = false;
        // Consecutive entries can belong to the same cast.
        if (pSource == pPrevious) continue;
        pPrevious = pSource;
        BaseObject* pObject = GetDisplayObject(pEntry);
        sprintf(pcText, pObject->GetName());
        if (!(g_auiEffectFlags[pIcon->m_pEffect->m_iID] & (EFFECT_FLAG_TARGET_SKILL | EFFECT_FLAG_TARGET_ATTRIBUTE))) {
            if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT) {
                for (i = 0; i < 8; i++) {
                    if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pEnchantment, i).m_sEffectID)
                        AppendMagnitude(pcText, pIcon, pSource, i);
                }
            } else if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY) {
                // This scan uses the spell layout even for alchemy. The targeted scan below uses Alchemy.
                for (i = 0; i < 8; i++) {
                    if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pSpell, i).m_sEffectID)
                        AppendMagnitude(pcText, pIcon, pSource, i);
                }
            } else {
                for (i = 0; i < 8; i++) {
                    if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pSpell, i).m_sEffectID)
                        AppendMagnitude(pcText, pIcon, pSource, i);
                }
            }
        } else {
            // Each target gets its own label. Rebuild the name before adding the target and magnitude.
            if (GetItem(*pEntry)) {
                const unsigned char ucKind = pSource->m_kSourceCombo.m_ucSourceType;
                if (ucKind == MAGIC_SOURCE_ENCHANTMENT) {
                    for (i = 0; i < 8; i++) {
                        if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pEnchantment, i).m_sEffectID) {
                            sprintf(pcText, GetDisplayName(pEntry));
                            APPEND_TARGET(pcText, pIcon, pSource->m_kSourceCombo.m_pEnchantment, i, "%s %s%s%s", " %s %s%s%s", " (");
                            sprintf(pcText, "%s%s %d", pcText, ":", pSource->GetMagnitudeForIndex(i));
                            if (pIcon->m_pEffect->m_iID == EFFECT_FORTIFY_MAGICKA_MULTIPLIER) {
                                float fMagnitude = pSource->GetMagnitudeForIndex(i) * 0.1f;
                                sprintf(pcText, "%s %.1f%s", pcText, fMagnitude, SETTING_TEXT(GMST_sXTimesINT));
                            }
                            pHelp->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            bAdded = true;
                        }
                    }
                } else if (ucKind == MAGIC_SOURCE_ALCHEMY) {
                    for (i = 0; i < 8; i++) {
                        if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pAlchemy, i).m_sEffectID) {
                            sprintf(pcText, GetDisplayName(pEntry));
                            APPEND_TARGET(pcText, pIcon, pSource->m_kSourceCombo.m_pAlchemy, i, "%s%s%s%s", "%s%s%s%s", " (");
                            sprintf(pcText, "%s%s %d", pcText, ":", pSource->GetMagnitudeForIndex(i));
                            if ((float)pSource->GetMagnitudeForIndex(i) == 1.0f)
                                sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                            else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                            pHelp->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                            bAdded = true;
                        }
                    }
                }
            } else {
                for (i = 0; i < 8; i++) {
                    if (pIcon->m_pEffect->m_iID == GetSlot(pSource->m_kSourceCombo.m_pSpell, i).m_sEffectID) {
                        sprintf(pcText, GetDisplayName(pEntry));
                        APPEND_TARGET(pcText, pIcon, pSource->m_kSourceCombo.m_pSpell, i, "%s%s%s%s", "%s%s%s%s", "(");
                        sprintf(pcText, "%s%s %d", pcText, ":", pSource->GetMagnitudeForIndex(i));
                        if ((float)pSource->GetMagnitudeForIndex(i) == 1.0f)
                            sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoint));
                        else sprintf(pcText, "%s %s", pcText, SETTING_TEXT(GMST_spoints));
                        pHelp->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
                        bAdded = true;
                    }
                }
            }
        }
        if (!bAdded) pHelp->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    }
    pHelp->PerformLayout(1);
    UI_ExpireHelpMenu();
    return true;
}

#undef APPEND_TARGET
#undef SETTING_TEXT
