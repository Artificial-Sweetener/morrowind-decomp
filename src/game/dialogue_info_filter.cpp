// TES3::DialogueInfo: test a response against the speaker and the player.
#include <stdlib.h>
#include <string.h>
#include <game/dialogue.h>
#include <game/actor.h>
#include <game/ai_behavior.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/kill_counter.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/ui.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

extern Dialogue* g_pServiceRefusal;            // 0x00793308
extern const char* g_apcConditionFunctions[];  // 0x00793350
extern const char g_acMissingCondition[];      // 0x00793e00

// SCVR condition types.
enum {
    CONDITION_FUNCTION = 1,
    CONDITION_GLOBAL,
    CONDITION_LOCAL,
    CONDITION_JOURNAL,
    CONDITION_ITEM,
    CONDITION_DEAD,
    CONDITION_NOT_ACTOR,
    CONDITION_NOT_FACTION,
    CONDITION_NOT_CLASS,
    CONDITION_NOT_RACE,
    CONDITION_NOT_CELL,
    CONDITION_NOT_LOCAL
};

// The order of the operators in the dialogue record.
enum {
    COMPARE_EQUAL,
    COMPARE_NOT_EQUAL,
    COMPARE_GREATER,
    COMPARE_GREATER_OR_EQUAL,
    COMPARE_LESS,
    COMPARE_LESS_OR_EQUAL
};

// The function numbers in g_apcConditionFunctions. The skill checks form
// one consecutive range starting at Block.
enum {
    REACTION_LOW = 0,
    REACTION_HIGH = 1,
    RANK_REQUIREMENT = 2,
    REPUTATION = 3,
    HEALTH_PERCENT = 4,
    PC_REPUTATION = 5,
    PC_LEVEL = 6,
    PC_HEALTH_PERCENT = 7,
    PC_MAGICKA = 8,
    PC_FATIGUE = 9,
    PC_STRENGTH = 10,
    PC_BLOCK = 11,
    PC_SEX = 38,
    PC_EXPELLED = 39,
    PC_COMMON_DISEASE = 40,
    PC_BLIGHT_DISEASE = 41,
    PC_CLOTHING_MODIFIER = 42,
    PC_CRIME_LEVEL = 43,
    SAME_SEX = 44,
    SAME_RACE = 45,
    SAME_FACTION = 46,
    FACTION_RANK_DIFFERENCE = 47,
    DETECTED = 48,
    ALARMED = 49,
    CHOICE = 50,
    PC_INTELLIGENCE = 51,
    PC_WILLPOWER = 52,
    PC_AGILITY = 53,
    PC_SPEED = 54,
    PC_ENDURANCE = 55,
    PC_PERSONALITY = 56,
    PC_LUCK = 57,
    PC_CORPRUS = 58,
    WEATHER = 59,
    PC_VAMPIRE = 60,
    LEVEL = 61,
    ATTACKED = 62,
    TALKED_TO_PC = 63,
    PC_HEALTH = 64,
    CREATURE_TARGET = 65,
    FRIEND_HIT = 66,
    FIGHT = 67,
    HELLO = 68,
    ALARM = 69,
    FLEE = 70,
    SHOULD_ATTACK = 71,
    WEREWOLF = 72,
    PC_WEREWOLF_KILLS = 73
};

static inline bool CompareValue(float fValue, float fExpected, int i) {
    switch ((signed char)g_akDialogueLoadConditionals[i].m_ucCompareOperator) {
    case COMPARE_EQUAL:            if (fValue != fExpected) return false; break;
    case COMPARE_NOT_EQUAL:        if (fValue == fExpected) return false; break;
    case COMPARE_GREATER:          if (fValue <= fExpected) return false; break;
    case COMPARE_GREATER_OR_EQUAL: if (fValue < fExpected) return false; break;
    case COMPARE_LESS:             if (fValue >= fExpected) return false; break;
    case COMPARE_LESS_OR_EQUAL:    if (fValue > fExpected) return false; break;
    }
    return true;
}

// Loading the threshold here keeps the local and journal comparisons in
// their own stack slots. The global and kill checks read it before the call.
static inline bool CompareCondition(float fValue, int i) {
    float fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
    return CompareValue(fValue, fExpected, i);
}

static inline float GetLocalValue(ScriptVariables* pVars, int i) {
    float fValue = 0.0f;
    switch (g_akDialogueLoadConditionals[i].m_cConstantType) {
    case 's': fValue = pVars->m_psShortValues[(unsigned short)g_akDialogueLoadConditionals[i].m_sLocalVarIndex]; break;
    case 'l': fValue = pVars->m_plLongValues[(unsigned short)g_akDialogueLoadConditionals[i].m_sLocalVarIndex]; break;
    case 'f': fValue = pVars->m_pfFloatValues[(unsigned short)g_akDialogueLoadConditionals[i].m_sLocalVarIndex]; break;
    }
    return fValue;
}

bool DialogueInfo::Filter(Object* pActor, Reference* pReference, bool bCheckDisposition, Dialogue* pDialogue) {
    if (GetDeleted()) return false;
    ConditionInfoToMemberVars();
    if (pActor->m_kObjectType.Get() == OBJECT_TYPE_REFERENCE) {
        pActor = ((Reference*)pActor)->m_pBaseObject;
    }
    if (g_pDialogueLoadActor) {
        int iType = pActor->m_kObjectType.Get();
        if (iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_CONTAINER || iType == OBJECT_TYPE_NPC) {
            if (g_pDialogueLoadActor != ((Actor*)pActor)->GetBaseActor()) return false;
        } else if (g_pDialogueLoadActor != pActor) return false;
    }
    if (g_pDialogueLoadCell) {
        Cell* pCell = g_pDataHandler->GetCurrentCell();
        if (!pCell) return false;
        if (_strnicmp(g_pDialogueLoadCell->GetObjectID(), pCell->GetObjectID(),
                      strlen(g_pDialogueLoadCell->GetObjectID()))) return false;
    }

    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    Actor* pPC = pPlayer->m_pNPCInstance;
    if (g_pDialogueLoadPCFaction) {
        if (!g_pDialogueLoadPCFaction->GetPlayerJoined()) return false;
        if (m_cPCRank != -1 && m_cPCRank > g_pDialogueLoadPCFaction->GetEffectivePlayerRank()) return false;
    } else if (m_cPCRank != -1 && pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
        Actor* pBase = pActor->IsActorInstance() ? ((Actor*)pActor)->GetBaseActor() : (Actor*)pActor;
        if (pBase->GetFaction()) {
            if (m_cPCRank > pBase->GetFaction()->GetEffectivePlayerRank()) return false;
        } else return false;
    }

    int i = 0;
    do {
        switch ((signed char)g_akDialogueLoadConditionals[i].m_ucType) {
        case CONDITION_LOCAL: {
            Script* pScript = pActor->GetScript();
            if (!pScript) return false;
            int iIndex = (unsigned short)g_akDialogueLoadConditionals[i].m_sLocalVarIndex;
            if (!pScript->GetLocalVarIndexAndType((const char*)g_akDialogueLoadConditionals[i].m_pValue, &iIndex)) {
                g_akDialogueLoadConditionals[i].m_sLocalVarIndex = iIndex;
                return false;
            }
            g_akDialogueLoadConditionals[i].m_sLocalVarIndex = iIndex;
            if (pReference && !CompareCondition(GetLocalValue(pReference->GetScriptVariables(), i), i)) return false;
            break;
        }
        case CONDITION_NOT_LOCAL: {
            Script* pScript = pActor->GetScript();
            if (!pScript) break;
            int iIndex = (unsigned short)g_akDialogueLoadConditionals[i].m_sLocalVarIndex;
            if (!pScript->GetLocalVarIndexAndType((const char*)g_akDialogueLoadConditionals[i].m_pValue, &iIndex)) {
                g_akDialogueLoadConditionals[i].m_sLocalVarIndex = iIndex;
                break;
            }
            g_akDialogueLoadConditionals[i].m_sLocalVarIndex = iIndex;
            if (pReference && CompareCondition(GetLocalValue(pReference->GetScriptVariables(), i), i)) return false;
            break;
        }
        case CONDITION_GLOBAL: {
            if (!pReference) break;
            GlobalVariable* pGlobal = (GlobalVariable*)g_akDialogueLoadConditionals[i].m_pValue;
            switch (pGlobal->m_cValueType) {
            case 's':
                if (!CompareValue((short)pGlobal->m_fValue, g_akDialogueLoadConditionals[i].m_fCompareValue, i)) return false;
                break;
            case 'l':
                if (!CompareValue((long)pGlobal->m_fValue, g_akDialogueLoadConditionals[i].m_fCompareValue, i)) return false;
                break;
            case 'f':
                if (!CompareValue(pGlobal->m_fValue, g_akDialogueLoadConditionals[i].m_fCompareValue, i)) return false;
                break;
            }
            break;
        }
        case CONDITION_NOT_ACTOR:
            if (g_akDialogueLoadConditionals[i].m_pValue) {
                int iType = pActor->m_kObjectType.Get();
                if (iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_CONTAINER || iType == OBJECT_TYPE_NPC) {
                    if (g_akDialogueLoadConditionals[i].m_pValue == ((Actor*)pActor)->GetBaseActor()) return false;
                } else if (g_akDialogueLoadConditionals[i].m_pValue == pActor) return false;
            }
            break;
        case CONDITION_NOT_FACTION:
            if (g_akDialogueLoadConditionals[i].m_pValue && g_akDialogueLoadConditionals[i].m_pValue == pActor->GetFaction()) return false;
            break;
        case CONDITION_NOT_CLASS:
            if (g_akDialogueLoadConditionals[i].m_pValue && g_akDialogueLoadConditionals[i].m_pValue == pActor->GetClass()) return false;
            break;
        case CONDITION_NOT_RACE:
            if (g_akDialogueLoadConditionals[i].m_pValue && g_akDialogueLoadConditionals[i].m_pValue == pActor->GetRace()) return false;
            break;
        case CONDITION_NOT_CELL:
            if (g_akDialogueLoadConditionals[i].m_pValue) {
                Cell* pCurrent = g_pDataHandler->GetCurrentCell();
                if (!pCurrent) return false;

                if (!_strnicmp(((Cell*)g_akDialogueLoadConditionals[i].m_pValue)->GetObjectID(),
                               pCurrent->GetObjectID(),
                               strlen(((Cell*)g_akDialogueLoadConditionals[i].m_pValue)->GetObjectID()))) return false;
            }
            break;
        case CONDITION_JOURNAL:
            if (!pReference) break;
            if (g_akDialogueLoadConditionals[i].m_pValue &&
                !CompareCondition(((Dialogue*)g_akDialogueLoadConditionals[i].m_pValue)->m_iJournalIndex, i)) return false;
            break;
        case CONDITION_ITEM:
            if (!pReference) break;
            if (g_akDialogueLoadConditionals[i].m_pValue) {
                ItemStack* pStack = pPC->m_kInventory.FindItemStack((BaseObject*)g_akDialogueLoadConditionals[i].m_pValue);
                float fCount = 0.0f;
                if (pStack) fCount = (float)abs(pStack->m_iCount);
                if (!CompareCondition(fCount, i)) return false;
            }
            break;
        case CONDITION_DEAD:
            if (!pReference) break;
            if (g_akDialogueLoadConditionals[i].m_pValue) {
                float fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                float fKills = (float)(unsigned int)g_pWorldController->m_pPlayerKills->GetKillCount(
                    (Actor*)g_akDialogueLoadConditionals[i].m_pValue);
                if (!CompareValue(fKills, fExpected, i)) return false;
            }
            break;
        case CONDITION_FUNCTION: {
            if (!pReference) break;
            float fValue = 0.0f;
            float fExpected = 0.0f;
            MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
            int iFunction = (int)g_akDialogueLoadConditionals[i].m_pValue;
            switch (iFunction) {
            case REACTION_LOW:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC && pActor->GetFaction())
                    fValue = (float)pActor->GetFaction()->GetLowestJoinedReaction(0);
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case REACTION_HIGH:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC && pActor->GetFaction())
                    fValue = (float)pActor->GetFaction()->GetHighestJoinedReaction(0);
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case RANK_REQUIREMENT:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC && pActor->GetFaction())
                    fValue = (float)pActor->GetFaction()->GetAdvancementPotential();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case REPUTATION:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC)
                    fValue = (float)((MobileNPC*)pMobile)->GetInstanceReputation();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case HEALTH_PERCENT:
                if (pMobile && pMobile->IsActor()) fValue = pMobile->m_kHealth.GetNormalized() * 100.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_REPUTATION:
                fValue = (float)pPlayer->GetInstanceReputation();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_LEVEL:
                fValue = (float)pPC->GetLevel();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_HEALTH_PERCENT:
                fValue = pPlayer->m_kHealth.GetNormalized() * 100.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_MAGICKA:
                fValue = pPlayer->m_kMagicka.GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_FATIGUE:
                fValue = pPlayer->m_kFatigue.GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_STRENGTH:
                fValue = pPlayer->m_akAttributes[0].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_INTELLIGENCE:
                fValue = pPlayer->m_akAttributes[1].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_WILLPOWER:
                fValue = pPlayer->m_akAttributes[2].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_AGILITY:
                fValue = pPlayer->m_akAttributes[3].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_SPEED:
                fValue = pPlayer->m_akAttributes[4].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_ENDURANCE:
                fValue = pPlayer->m_akAttributes[5].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_PERSONALITY:
                fValue = pPlayer->m_akAttributes[6].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_LUCK:
                fValue = pPlayer->m_akAttributes[7].GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            // The 27 skill functions run from Block to Hand-to-Hand.
            case PC_BLOCK: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
            case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28:
            case 29: case 30: case 31: case 32: case 33: case 34: case 35: case 36: case 37:
                fValue = pPlayer->GetSkillStatistic(iFunction - PC_BLOCK)->GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_SEX:
                fValue = (float)pPC->IsFemale();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_EXPELLED:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC && pActor->GetFaction())
                    fValue = (float)pActor->GetFaction()->GetPlayerExpelled();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            // Both values are live before these loops, even with no active effects.
            case PC_COMMON_DISEASE: {
                fValue = 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                for (ActiveMagicEffectIterator it = pPlayer->m_kActiveMagicEffects.begin();
                     it != pPlayer->m_kActiveMagicEffects.end(); it++) {
                    MagicSourceInstance* pInstance = g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(
                        (*it).m_uiMagicInstanceSerial);
                    if (pInstance && pInstance->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL &&
                        pInstance->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_DISEASE) {
                        fValue = 1.0f;
                        break;
                    }
                }
                break;
            }
            case PC_BLIGHT_DISEASE: {
                fValue = 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                for (ActiveMagicEffectIterator it = pPlayer->m_kActiveMagicEffects.begin();
                     it != pPlayer->m_kActiveMagicEffects.end(); it++) {
                    MagicSourceInstance* pInstance = g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(
                        (*it).m_uiMagicInstanceSerial);
                    if (pInstance && pInstance->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_SPELL &&
                        pInstance->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_BLIGHT) {
                        fValue = 1.0f;
                        break;
                    }
                }
                break;
            }

            case PC_CORPRUS: {
                fValue = 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                for (ActiveMagicEffectIterator it = pPlayer->m_kActiveMagicEffects.begin();
                     it != pPlayer->m_kActiveMagicEffects.end(); it++) {
                    if ((*it).m_sMagicEffectID == 132) {
                        fValue = 1.0f;
                        break;
                    }
                }
                break;
            }
            case PC_VAMPIRE: {
                fValue = 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                for (ActiveMagicEffectIterator it = pPlayer->m_kActiveMagicEffects.begin();
                     it != pPlayer->m_kActiveMagicEffects.end(); it++) {
                    if ((*it).m_sMagicEffectID == 133) {
                        fValue = 1.0f;
                        break;
                    }
                }
                break;
            }
            case PC_CLOTHING_MODIFIER: {
                IteratedList& kEquipment = pPlayer->m_pNPCInstance->m_kEquipment;
                for (IteratedList::Node* pNode = kEquipment.GetFirst(); pNode; pNode = kEquipment.GetNext()) {
                    EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
                    int iType = pStack->m_pObject->m_kObjectType.Get();
                    if (iType == OBJECT_TYPE_ARMOR || iType == OBJECT_TYPE_CLOTHING)
                        fValue += pStack->m_pObject->GetValue();
                }
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            }
            case PC_CRIME_LEVEL:
                fValue = (float)pPlayer->GetBounty();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            // The three sameness tests always compare for equality.
            case SAME_SEX:
                fValue = pPC->IsFemale() == pActor->IsFemale() ? 1.0f : 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                g_akDialogueLoadConditionals[i].m_ucCompareOperator = COMPARE_EQUAL;
                break;
            case SAME_RACE:
                fValue = pPC->GetRace() == pActor->GetRace() ? 1.0f : 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                g_akDialogueLoadConditionals[i].m_ucCompareOperator = COMPARE_EQUAL;
                break;
            case SAME_FACTION: {
                Faction* pFaction = pActor->GetFaction();
                if (pFaction && pFaction->GetPlayerJoined()) fValue = 1.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                g_akDialogueLoadConditionals[i].m_ucCompareOperator = COMPARE_EQUAL;
                break;
            }
            case FACTION_RANK_DIFFERENCE:
                if (pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC && pActor->GetFaction())
                    fValue = (float)pActor->GetFaction()->GetEffectivePlayerRank() -
                             (float)pActor->GetFactionRank();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case DETECTED:
                fValue = (float)g_pWorldController->m_pMobManager->m_pProcessManager->DetectByActor(pMobile, pPlayer);
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case ALARMED:
                fValue = pMobile->m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_ALARMED ? 1.0f : 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case CHOICE: { // Choice applies only to the topic currently on screen.
                Element* pMenu = UI_FindMenu(g_idMenuDialog);
                if (!pMenu) return false;
                UI_ID id = g_idPartHyperText_dialog;
                Dialogue* pTopic = (Dialogue*)pMenu->GetProperty(id, 8, 0, 0).m_pPointer;
                if (!pTopic) return false;
                IteratedList* pTopics = g_pDataHandler->m_pNonDynamicData->m_pDialogues;
                Dialogue* pOwner;
                for (IteratedList::Node* pNode = pTopics->GetFirst(); pNode; pNode = pTopics->GetNext()) {
                    pOwner = (Dialogue*)pNode->m_pData;
                    IteratedList& kInfos = pOwner->m_kInfos;
                    for (IteratedList::Node* pInfo = kInfos.GetFirst(); pInfo; pInfo = kInfos.GetNext()) {
                        if (pInfo->m_pData == this) goto found;
                    }
                }
                pOwner = 0;
            found:
                if (pTopic != pOwner) return false;
                fValue = (float)UI_GetDialogAnswer();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                if (fValue == -1.0f) return false;
                break;
            }
            case WEATHER:
                if (g_pDataHandler->m_pCurrentInteriorCell != 0) return false;
                fValue = (float)g_pWorldController->m_pWeatherController->GetCurrentWeatherIndex();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case LEVEL:
                fValue = (float)pActor->GetLevel();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case ATTACKED:
                fValue = (float)pMobile->GetFlagAttacked();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case TALKED_TO_PC:
                fValue = (float)(bool)((pMobile->m_uiActorFlags >> 12) & 1);
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_HEALTH:
                fValue = pPlayer->m_kHealth.GetCurrent();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case CREATURE_TARGET: {
                MobileActor* pTarget = pMobile->m_kActionData.m_pTarget;
                if (pTarget) {
                    if (!pTarget->m_cActorType) fValue = 1.0f;
                    else if (pTarget->GetFlagWerewolf()) fValue = 2.0f;
                }
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            }
            case FRIEND_HIT:
                fValue = (float)pMobile->m_cFriendlyFireHitCount;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case FIGHT:
                fValue = (float)pMobile->m_iFight;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case HELLO:
                fValue = (float)pMobile->m_iHello;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case ALARM:
                fValue = (float)pMobile->m_iAlarm;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case FLEE:
                fValue = (float)pMobile->m_iFlee;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case SHOULD_ATTACK:
                fValue = pMobile->GetActionWeightFight(pPlayer) >= 100.0f ? 1.0f : 0.0f;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case WEREWOLF:
                fValue = (float)pMobile->GetFlagWerewolf();
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            case PC_WEREWOLF_KILLS:
                fValue = (float)(unsigned int)g_pWorldController->m_pPlayerKills->m_iWerewolfKills;
                fExpected = g_akDialogueLoadConditionals[i].m_fCompareValue;
                break;
            default:
                ReportWarning(g_acMissingCondition, g_apcConditionFunctions[iFunction]);
                break;
            }
            if (!CompareValue(fValue, fExpected, i)) return false;
            break;
        }
        }
    } while (++i < 6);

    if (pActor->m_kObjectType.Get() == OBJECT_TYPE_CREATURE) {
        if (g_pDialogueLoadActor == ((Actor*)pActor)->GetBaseActor()) return true;
        return false;
    }
    if (pReference) {
        MobileNPC* pNPC = (MobileNPC*)pReference->GetAttachedMobileObject();
        if (pDialogue == g_pServiceRefusal) {
            if (m_iDispositionOrJournalIndex && pNPC && bCheckDisposition && pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC &&
                pNPC->GetDisposition() >= m_iDispositionOrJournalIndex) return false;
        } else if (pNPC && bCheckDisposition && pActor->m_kObjectType.Get() == OBJECT_TYPE_NPC &&
                   pNPC->GetDisposition() < m_iDispositionOrJournalIndex) return false;
    }
    if (g_pDialogueLoadRace && g_pDialogueLoadRace != pActor->GetRace()) return false;
    if (g_pDialogueLoadClass && g_pDialogueLoadClass != pActor->GetClass()) return false;
    if (g_pDialogueLoadNPCFaction) {
        if (g_pDialogueLoadNPCFaction == (Faction*)-1) {
            if (pActor->GetFaction()) return false;
        } else if (g_pDialogueLoadNPCFaction != pActor->GetFaction()) return false;
    }
    if (m_cNPCRank != -1) {
        if (pActor->m_kObjectType.Get() != OBJECT_TYPE_NPC || !pActor->GetFaction()) return false;
        if (pActor->GetFactionRank() < m_cNPCRank) return false;
    }
    if (m_cNPCSex != -1 && m_cNPCSex != pActor->IsFemale()) return false;
    return true;
}
