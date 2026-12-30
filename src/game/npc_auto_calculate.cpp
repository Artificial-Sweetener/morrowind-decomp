// Automatic stats and starting spells for an NPC record.
#include <game/npc.h>
#include <game/cell.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/race.h>
#include <game/skill.h>
#include <game/util.h>
#include <limits.h>
#include <string.h>

enum {
    GMST_fAutoSpellChance = 0x423,
    GMST_fAutoPCSpellChance = 0x424,
    GMST_iAutoSpellTimesCanCast = 0x425,
    GMST_iAutoSpellAttSkillMin = 0x426,
    GMST_iAutoSpellAlterationMax = 0x427,
    GMST_iAutoPCSpellMax = 0x42D,
    GMST_iAutoRepFacMod = 0x42E,
    GMST_iAutoRepLevMod = 0x42F
};

struct StartingSpells {
    int iCount;
    int iLimit;
    bool bFull;
    int iLowestCost;
    Spell* pCheapest;
};

static inline bool IsStartingSpell(Spell* pSpell) {
    return (pSpell->m_usSpellFlags >> 1) & 1;
}

void NPC::AutoCalculate() {
    int iLevels = (unsigned short)m_sLevel - 1;
    if (!m_pRace) return;
    Class* pClass = m_pClass;
    if (!pClass) return;

    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    bool bPlayer = false;
    if (!_stricmp("Player", PhysicalObject::GetObjectID())) bPlayer = true;

    // Each governed skill contributes to its attribute once per level after the first.
    float fValue;
    for (int iAttribute = 0; iAttribute < 8; iAttribute++) {
        if (m_uiActorFlags & 1) fValue = (int)m_pRace->m_akBaseAttributes[iAttribute].m_uiFemale;
        else fValue = (int)m_pRace->m_akBaseAttributes[iAttribute].m_uiMale;
        if (iAttribute == pClass->m_aiAttributes[0] || iAttribute == pClass->m_aiAttributes[1]) fValue += 10.0f;

        for (int iSkill = 0; iSkill < SKILL_COUNT; iSkill++) {
            if (pData->GetSkill(iSkill)->m_iGoverningAttribute == iAttribute) {
                int iType = 0;
                int* piPair = pClass->m_aiSkills;
                for (int i = 0; i < 5; i++, piPair += 2) {
                    Skill* pMajor = pData->GetSkill(piPair[1]);
                    Skill* pMinor = pData->GetSkill(piPair[0]);
                    if (piPair[1] == iSkill && pMajor->m_iGoverningAttribute == iAttribute) iType = 1;
                    else if (piPair[0] == iSkill && pMinor->m_iGoverningAttribute == iAttribute) iType = -1;
                }
                switch (iType) {
                default: fValue += iLevels * 0.2f; break;
                case 1: fValue += (float)iLevels; break;
                case -1: fValue += iLevels * 0.5f; break;
                }
            }
        }
        if (fValue > 100.0f) fValue = 100.0f;
        m_aucAttributes[iAttribute] = FloatToInt(fValue);
    }

    for (int iSkill = 0; iSkill < SKILL_COUNT; iSkill++) {
        int iType = 0;
        for (int i = 0; i < 5; i++) {
            if (pClass->m_aiSkills[2 * i + 1] == iSkill) iType = 1;
            else if (pClass->m_aiSkills[2 * i] == iSkill) iType = -1;
        }
        float fLevels;
        switch (iType) {
        default:
            fLevels = (float)iLevels;
            fValue = fLevels * 0.1f + 5.0f;
            break;
        case 1:
            fLevels = (float)iLevels;
            fValue = fLevels + 30.0f;
            break;
        case -1:
            fLevels = (float)iLevels;
            fValue = fLevels + 15.0f;
            break;
        }
        if (pClass->m_iSpecialization == pData->GetSkill(iSkill)->GetSpecialization()) {
            fValue += 5.0f;
            fValue += fLevels * 0.5f;
        }
        for (int j = 0; j < 7; j++) {
            if (m_pRace->m_akSkillBonuses[j].m_iSkill == iSkill)
                fValue += (int)m_pRace->m_akSkillBonuses[j].m_uiBonus;
        }
        if (fValue > 100.0f) fValue = 100.0f;
        m_aucSkills[iSkill] = FloatToInt(fValue);
    }

    int iHealthGain = 4;
    if (pClass->m_aiAttributes[0] == ATTRIBUTE_ENDURANCE || pClass->m_aiAttributes[1] == ATTRIBUTE_ENDURANCE)
        iHealthGain = 5;
    if (pClass->m_iSpecialization == 0) iHealthGain++;
    else if (pClass->m_iSpecialization == 1) iHealthGain--;
    NPCStats* pStats = (NPCStats*)&m_sLevel;
    m_sHealth = ((pStats->m_aucAttributes[ATTRIBUTE_ENDURANCE] + pStats->m_aucAttributes[ATTRIBUTE_STRENGTH]) >> 1)
              + iHealthGain * iLevels;
    float fMult;
    if (bPlayer) fMult = g_pDataHandler->GetGameSetting(GMST_fPCbaseMagickaMult)->m_fValue;
    else fMult = g_pDataHandler->GetGameSetting(GMST_fNPCbaseMagickaMult)->m_fValue;
    m_sMagicka = m_aucAttributes[ATTRIBUTE_INTELLIGENCE] * fMult;
    m_sFatigue = m_aucAttributes[ATTRIBUTE_AGILITY] + m_aucAttributes[ATTRIBUTE_WILLPOWER]
               + pStats->m_aucAttributes[ATTRIBUTE_ENDURANCE] + pStats->m_aucAttributes[ATTRIBUTE_STRENGTH];

    if (m_pFaction) {
        m_ucInitialReputation = (m_ucFactionRank + 1) * g_pDataHandler->GetGameSetting(GMST_iAutoRepFacMod)->m_lValue
                              + iLevels * g_pDataHandler->GetGameSetting(GMST_iAutoRepLevMod)->m_lValue;
    } else m_ucInitialReputation = 0;

    Class* pServicesClass = m_pClass;
    if (pServicesClass) ((AIConfig*)GetAIConfig())->m_uiMerchantFlags = pServicesClass->m_uiServices;
    else ((AIConfig*)GetAIConfig())->m_uiMerchantFlags = 0;

    float fChance;
    if (bPlayer) fChance = g_pDataHandler->GetGameSetting(GMST_fAutoPCSpellChance)->m_fValue;
    else fChance = g_pDataHandler->GetGameSetting(GMST_fAutoSpellChance)->m_fValue;
    int iCasts = 1;
    if (!bPlayer) iCasts = g_pDataHandler->GetGameSetting(GMST_iAutoSpellTimesCanCast)->m_lValue;
    int iMinimum = g_pDataHandler->GetGameSetting(GMST_iAutoSpellAttSkillMin)->m_lValue;

    // NPCs have one limit per school. The player has a single limit for the whole list.
    StartingSpells akSchools[6];
    if (!bPlayer) {
        for (int i = 0; i < 6; i++) {
            akSchools[i].iCount = 0;
            akSchools[i].iLimit = g_pDataHandler->GetGameSetting(GMST_iAutoSpellAlterationMax + i)->m_lValue;
            akSchools[i].bFull = akSchools[i].iLimit <= 0;
            akSchools[i].iLowestCost = INT_MAX;
            akSchools[i].pCheapest = 0;
        }
    }

    int iPlayerLimit = g_pDataHandler->GetGameSetting(GMST_iAutoPCSpellMax)->m_lValue;
    bool bFull = false;
    int iLowestCost = INT_MAX;
    Spell* pCheapest = 0;
    SpellList* pList = &m_kSpellList;
    pList->RemoveAll();
    ReferenceList* pSpells = g_pDataHandler->m_pNonDynamicData->m_pSpells;
    Spell* pNext = (Spell*)pSpells->GetHead();
    while (pNext) {
        Spell* pSpell = pNext;
        SpellData* pSpellData = pSpell->GetData();
        pNext = (Spell*)pSpells->GetNext((Reference*)pNext);
        if (pSpell->GetDeleted() || pSpellData->m_cCastType != SPELL_CAST_SPELL) continue;
        if (!bPlayer) {
            if (!pSpell->GetAutoCalc()) continue;
            if ((unsigned short)m_sMagicka < pSpellData->m_usMagickaCost * iCasts) continue;
            SpellList* pAbilities = m_pRace->m_pAbilities;
            if (pAbilities->ContainsObject(pSpell)) continue;
            // The first empty effect ends an NPC scan. The player checks all eight slots.
            bool bMore;
            int i = 0;
            Effect* pEffect = pSpellData->m_akEffects;
            do {
                short sID = pEffect->m_sEffectID;
                bMore = false;
                if (sID != -1) {
                    bMore = true;
                    unsigned int uiFlags = g_auiEffectFlags[sID];
                    if (uiFlags & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                        if (m_aucAttributes[pEffect->m_cAttributeID] < iMinimum) goto nextSpell;
                    } else if (uiFlags & EFFECT_FLAG_TARGET_SKILL) {
                        if (m_aucSkills[pEffect->m_cSkillID] < iMinimum) goto nextSpell;
                    }
                }
                // VC6 keeps the end-of-list test before both increments through this reference.
                const bool& rbMore = bMore;
                if (!rbMore) break;
                ++i;
                ++pEffect;
            } while (i < 8);
            int iSchool = pSpell->GetLeastProficientSchool(this);
            if (iSchool == -1) continue;
            bool bSchoolFull = akSchools[iSchool].bFull;
            bool* pbFull = &akSchools[iSchool].bFull;
            if (bSchoolFull) {
                int iCost = pSpellData->m_usMagickaCost;
                if (iCost <= akSchools[iSchool].iLowestCost) continue;
            }
            if (pSpell->CalculateCastChanceForNPC(this, iSchool) < fChance) continue;
            pList->AddByObject(pSpell);
            if (bSchoolFull) {
                pList->RemoveByObject(akSchools[iSchool].pCheapest);
                // The replacement comes from the entire spell list, even for a school cap.
                Spell* pLowest = pList->GetCheapest();
                akSchools[iSchool].pCheapest = pLowest;
                akSchools[iSchool].iLowestCost = pLowest->m_usMagickaCost;
            } else {
                ++akSchools[iSchool].iCount;
                int iCost = pSpellData->m_usMagickaCost;
                if (iCost < akSchools[iSchool].iLowestCost) {
                    akSchools[iSchool].iLowestCost = iCost;
                    akSchools[iSchool].pCheapest = pSpell;
                }
                if (akSchools[iSchool].iCount == akSchools[iSchool].iLimit) *pbFull = true;
            }
        } else {
            if (!IsStartingSpell(pSpell)) continue;
            if (bFull) {
                int iCost = pSpellData->m_usMagickaCost;
                if (iCost <= iLowestCost) continue;
            }
            if (pList->ContainsObject(pSpell)) continue;
            SpellList* pAbilities = m_pRace->m_pAbilities;
            if (pAbilities->ContainsObject(pSpell)) continue;
            if ((unsigned short)m_sMagicka < pSpellData->m_usMagickaCost) continue;
            if (pSpell->CalculateCastChanceForNPC(this, NO_MAGIC_SCHOOL) < fChance) continue;
            int i = 0;
            Effect* pEffect = pSpellData->m_akEffects;
            for (; i < 8; i++, pEffect++) {
                short sID = pEffect->m_sEffectID;
                if (sID != -1) {
                    unsigned int uiFlags = g_auiEffectFlags[sID];
                    if (uiFlags & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                        if (m_aucAttributes[pEffect->m_cAttributeID] < iMinimum) goto nextSpell;
                    } else if (uiFlags & EFFECT_FLAG_TARGET_SKILL) {
                        if (m_aucSkills[pEffect->m_cSkillID] < iMinimum) goto nextSpell;
                    }
                }
            }
            pList->AddByObject(pSpell);
            if (bFull) {
                pList->RemoveByObject(pCheapest);
                pCheapest = pList->GetCheapest();
                iLowestCost = pCheapest->m_usMagickaCost;
            } else {
                if (pSpellData->m_usMagickaCost < iLowestCost) {
                    iLowestCost = pSpellData->m_usMagickaCost;
                    pCheapest = pSpell;
                }
                if (m_kSpellList.m_kList.GetCount() == iPlayerLimit) bFull = true;
            }
        }
    nextSpell:;
    }
}
