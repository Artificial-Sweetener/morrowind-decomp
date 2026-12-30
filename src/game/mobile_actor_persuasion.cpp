// TES3::MobileActor: resolve persuasion against an NPC.
#include <stdio.h>
#include <stdlib.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

int UI_PermanentDispositionMod(int iDelta);   // 0x005c0860
int UI_TemporaryDispositionMod(int iDelta);   // 0x005c08e0

enum {
    GMST_fPersonalityMod = 0x47E,
    GMST_fLuckMod,
    GMST_fReputationMod,
    GMST_fLevelMod,
    GMST_fBribe10Mod,
    GMST_fBribe100Mod,
    GMST_fBribe1000Mod,
    GMST_fPerDieRollMult,
    GMST_fPerTempMult,
    GMST_iPerMinChance,
    GMST_iPerMinChange
};

enum PersuasionAction {
    PERSUADE_ADMIRE,
    PERSUADE_INTIMIDATE,
    PERSUADE_TAUNT,
    PERSUADE_BRIBE_10,
    PERSUADE_BRIBE_100,
    PERSUADE_BRIBE_1000,
    PERSUADE_OTHER
};

// MobileActor::GetFatigueTerm, inlined for each of the five scores on each side.
static inline float FatigueTerm(MobileActor* pActor) {
    float fMax = g_pWorldController->GetFloatGameSetting(GMST_fFatigueBase);
    float fFraction = 1.0f - pActor->m_kFatigue.GetNormalized();
    float fTerm = fMax - g_pWorldController->GetFloatGameSetting(GMST_fFatigueMult) * fFraction;
    if (fTerm < 0.0f) return 0.0f;
    return fTerm;
}

static inline void GetTradeStats(int iAction, float fSkillValue, float& fMercantile,
                                 float fBribe10, float fBribe100, float fBribe1000, float& fBribe) {
    fMercantile = fSkillValue;
    fBribe = 0.0f;
    if (iAction == PERSUADE_BRIBE_10) fBribe = fBribe10;
    else if (iAction == PERSUADE_BRIBE_100) fBribe = fBribe100;
    else if (iAction == PERSUADE_BRIBE_1000) fBribe = fBribe1000;
}

bool MobileActor::Persuade(int iRoll, int iAction) {
    if (m_cActorType != ACTOR_TYPE_NPC) return false;
    float fPersonalityMod = g_pWorldController->GetFloatGameSetting(GMST_fPersonalityMod);
    float fLuckMod = g_pWorldController->GetFloatGameSetting(GMST_fLuckMod);
    float fReputationMod = g_pWorldController->GetFloatGameSetting(GMST_fReputationMod);
    float fLevelMod = g_pWorldController->GetFloatGameSetting(GMST_fLevelMod);
    float fBribe10 = g_pWorldController->GetFloatGameSetting(GMST_fBribe10Mod);
    float fBribe100 = g_pWorldController->GetFloatGameSetting(GMST_fBribe100Mod);
    float fBribe1000 = g_pWorldController->GetFloatGameSetting(GMST_fBribe1000Mod);
    float fDieRollMult = g_pWorldController->GetFloatGameSetting(GMST_fPerDieRollMult);
    float fTempMult = g_pWorldController->GetFloatGameSetting(GMST_fPerTempMult);
    int iPermanent = 0;
    bool bSuccess = false;
    int iTemp = 0;
    int iFlee = 0;
    int iFight = 0;

    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    float fSpeech = pPlayer->GetSkillValue(SKILL_SPEECHCRAFT);
    float fPersonality = pPlayer->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent() / fPersonalityMod;
    float fLuck = pPlayer->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() / fLuckMod;
    float fReputation = pPlayer->GetInstanceReputation() * fReputationMod;
    float fLevel = pPlayer->m_pNPCInstance->GetLevel() * fLevelMod;
    float fMercantile = pPlayer->GetSkillValue(SKILL_MERCANTILE);
    float fBribe;
    // Sharing the Mercantile slot across input and output keeps the first action comparison in EAX.
    GetTradeStats(iAction, fMercantile, fMercantile, fBribe10, fBribe100, fBribe1000, fBribe);

    float fFatigue = FatigueTerm(g_pWorldController->GetMobilePlayer());
    float fPlayerBase = fReputation + fLuck + fPersonality + fSpeech;
    float fPlayerAdmire = fFatigue;
    fPlayerAdmire *= fPlayerBase;
    float fPlayerTaunt = FatigueTerm(g_pWorldController->GetMobilePlayer()) * fPlayerBase;
    float fPlayerIntimidate = FatigueTerm(g_pWorldController->GetMobilePlayer()) * fPlayerBase + fLevel;
    fFatigue = FatigueTerm(g_pWorldController->GetMobilePlayer());
    float fTrade = fMercantile + fLuck + fPersonality;
    float fPlayerBribe = fFatigue;
    fPlayerBribe *= fTrade;
    float fPlayerOther = FatigueTerm(g_pWorldController->GetMobilePlayer()) * fTrade;

    MobileNPC* pNPC = (MobileNPC*)this;
    float fNPCSpeech = GetSkillValue(SKILL_SPEECHCRAFT);
    float fNPCPersonality = m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent() / fPersonalityMod;
    float fNPCLuck = m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() / fLuckMod;
    float fNPCReputation = pNPC->GetInstanceReputation() * fReputationMod;
    float fNPCLevel = pNPC->m_pNPCInstance->GetLevel() * fLevelMod;
    float fNPCMercantile = GetSkillValue(SKILL_MERCANTILE);
    int iDisposition = pNPC->GetDisposition();
    fFatigue = FatigueTerm(this);
    float fNPCBase = fNPCReputation + fNPCLuck + fNPCPersonality + fNPCSpeech;
    float fNPCAdmire = fFatigue;
    fNPCAdmire *= fNPCBase;
    float fNPCTaunt = FatigueTerm(this) * fNPCBase;
    float fNPCIntimidate = FatigueTerm(this) * (fNPCLevel + fNPCReputation + fNPCLuck + fNPCPersonality + fNPCSpeech);
    fFatigue = FatigueTerm(this);
    float fNPCTrade = fNPCMercantile + fNPCReputation + fNPCLuck + fNPCPersonality;
    float fNPCBribe = fFatigue;
    fNPCBribe *= fNPCTrade;
    float fNPCOther = FatigueTerm(this);
    float fDisposition = 1.0f - abs(iDisposition - 50) * 0.02f;
    float fAdmire = (fPlayerAdmire - fNPCAdmire + 50.0f) * fDisposition;
    float fIntimidate = (fPlayerIntimidate - fNPCIntimidate + 50.0f) * fDisposition;
    float fTaunt = (fPlayerTaunt - fNPCTaunt + 50.0f) * fDisposition;
    float fBribeChance = (fPlayerBribe - fNPCBribe + 50.0f) * fDisposition + fBribe;
    float fOther = (fPlayerOther - fNPCOther * fNPCTrade + 50.0f) * fDisposition;

    if (iAction == PERSUADE_ADMIRE) {
        if (fAdmire < g_pWorldController->GetGameSettingValue(GMST_iPerMinChance)) {
            fAdmire = (float)g_pWorldController->GetGameSettingValue(GMST_iPerMinChance);
        }
        if (iRoll <= fAdmire) bSuccess = true;
        int iDelta = (int)((fAdmire - iRoll) * fDieRollMult);
        iTemp = iDelta;
        if (iDelta < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange) && bSuccess) {
            iTemp = g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            iPermanent = (int)(iTemp * fTempMult);
        } else {
            iPermanent = (int)(iDelta * fTempMult);
        }
    } else if (iAction == PERSUADE_INTIMIDATE) {
        if (fIntimidate < g_pWorldController->GetGameSettingValue(GMST_iPerMinChance)) {
            fIntimidate = (float)g_pWorldController->GetGameSettingValue(GMST_iPerMinChance);
        }
        int iDifference = fIntimidate != iRoll ? (int)(fIntimidate - iRoll) : 1;
        if (iRoll <= fIntimidate) {
            bSuccess = true;
            iFlee = (int)(fTempMult * (iDifference * fDieRollMult));
            iFight = (int)-(fTempMult * (iDifference * fDieRollMult));
            if (iFlee < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange)) {
                iFlee = g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            }
            if (abs(iFight) < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange)) {
                iFight = -g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            }
        }
        int iDelta = -abs((int)(iDifference * fDieRollMult));
        iTemp = iDelta;
        if (abs(iDelta) < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange) && bSuccess) {
            iTemp = -g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
        } else if (bSuccess) iPermanent = -(int)(iDelta * fTempMult);
        else iPermanent = (int)(iDelta * fTempMult);
    } else if (iAction == PERSUADE_TAUNT) {
        int iDifference = 0;
        if (fTaunt < g_pWorldController->GetGameSettingValue(GMST_iPerMinChance)) {
            fTaunt = (float)g_pWorldController->GetGameSettingValue(GMST_iPerMinChance);
        }
        if (fTaunt != iRoll) iDifference = abs((int)(fTaunt - iRoll));
        if (fTaunt > iRoll) {
            bSuccess = true;
            iFlee = (int)-(fTempMult * (iDifference * fDieRollMult));
            iFight = (int)(fTempMult * (iDifference * fDieRollMult));
            if (abs(iFlee) < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange)) {
                iFlee = -g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            }
            if (iFight < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange)) {
                iFight = g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            }
        }
        int iDelta = (int)-(iDifference * fDieRollMult);
        if (abs(iDelta) < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange) && bSuccess) {
            iTemp = -g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
        } else iTemp = iDelta;
        iPermanent = (int)(iTemp * fTempMult);
    } else if (iAction == PERSUADE_BRIBE_10 || iAction == PERSUADE_BRIBE_100 || iAction == PERSUADE_BRIBE_1000) {
        if (fBribeChance < g_pWorldController->GetGameSettingValue(GMST_iPerMinChance)) {
            fBribeChance = (float)g_pWorldController->GetGameSettingValue(GMST_iPerMinChance);
        }
        if (iRoll <= fBribeChance) bSuccess = true;
        iRoll = (int)((fBribeChance - iRoll) * fDieRollMult);
        iTemp = iRoll;
        if (iRoll < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange) && bSuccess) {
            iTemp = g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            iPermanent = (int)(iTemp * fTempMult);
        } else {
            iPermanent = (int)(iRoll * fTempMult);
        }
    } else if (iAction == PERSUADE_OTHER) {
        if (fOther < g_pWorldController->GetGameSettingValue(GMST_iPerMinChance)) {
            fOther = (float)g_pWorldController->GetGameSettingValue(GMST_iPerMinChance);
        }
        if (iRoll <= fOther) bSuccess = true;
        // This action checks the other score but computes the change from the bribe score.
        iTemp = (int)((fBribeChance - iRoll) * fDieRollMult);
        iPermanent = (int)(iPermanent * fTempMult);
        if (iPermanent < g_pWorldController->GetGameSettingValue(GMST_iPerMinChange) && bSuccess) {
            iTemp = g_pWorldController->GetGameSettingValue(GMST_iPerMinChange);
            iPermanent = (int)(iTemp * fTempMult);
        }
    }

    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    sprintf(pcBuffer, "> %s:  perm: %.2f  temp: %.2f  flee: %.2f  fight: %.2f",
            bSuccess ? "Succeed" : "Fail", iTemp, iPermanent, iFlee, iFight);
    DebugTrace("@#$ %s", pcBuffer);
    if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) {
        UI_ConsoleLogResult(pcBuffer, false);
    }
    sprintf(pcBuffer, "numbers %d %d", iPermanent, iTemp);
    DebugTrace(pcBuffer);
    UI_TemporaryDispositionMod(iPermanent);
    int iActual = pNPC->ModInstanceDisposition(iPermanent);
    if (iAction == PERSUADE_INTIMIDATE) {
        if (bSuccess) iTemp = -(int)(iActual / fTempMult);
    } else iTemp = (int)(iActual / fTempMult);
    iPermanent = pNPC->GetDisposition();
    iTemp = UI_PermanentDispositionMod(iTemp);
    ModFlee(iFlee);
    ModFight(iFight);
    if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) {
        sprintf(pcBuffer, "Perm Disp: %i   Temp Disp: %i", iTemp, iPermanent);
        UI_ConsoleLogResult(pcBuffer, false);
    }
    return bSuccess;
}
