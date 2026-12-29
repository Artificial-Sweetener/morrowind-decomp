// ProcessManager: whether an actor detects the sneaking player.
#include <math.h>
#include <stdio.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

void UI_PrintConsoleLine(const char* pcText, bool bDefaultColour);   // 0x005b2c20
float GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);       // 0x0053ad70: working name

// Kept out of game_setting_ids.h, where new names can change other files' code.
enum SneakGameSetting {
    GMST_fSneakDistanceBase = 0x4AD,
    GMST_fSneakDistanceMultiplier = 0x4AE,
    GMST_fSneakViewMult = 0x4B0,
    GMST_fSneakNoViewMult = 0x4B1,
    GMST_fSneakSkillMult = 0x4B2,
    GMST_fSneakBootMult = 0x4B3
};

static inline const char* GetID(MobileActor* pActor) { return pActor->m_pReference->m_pBaseObject->GetObjectID(); }

// Only the player can go undetected. Its Sneak, Agility and Luck, the weight of its
// boots, the distance and its fatigue, plus Chameleon and Invisibility, are set
// against the same skill and attributes of pActor, which notices less when blind or
// facing away. The result is also kept in pActor's flags.
bool ProcessManager::RollDetection(MobileActor* pActor, MobileActor* pTarget, int iUnknown) {   // 0x00570600
    if (g_pWorldController->GetMobilePlayer() != pTarget) return true;
    float fView = g_pWorldController->GetFloatGameSetting(GMST_fSneakNoViewMult);
    float fAngle = (float)fabs(pActor->GetViewToPointWithFacing(pActor->GetFacing(), pTarget->GetReferencePosition()));
    if (fAngle > 270.0f || fAngle < 90.0f) fView = g_pWorldController->GetFloatGameSetting(GMST_fSneakViewMult);

    float fSneak = 0.0f;
    if (pTarget->GetMovementBit(MOVEMENT_BIT_SNEAKING)) {
        fSneak = g_pWorldController->GetFloatGameSetting(GMST_fSneakSkillMult) * pTarget->GetSkillValue(SKILL_SNEAK);
        fSneak += pTarget->m_akAttributes[ATTRIBUTE_AGILITY].GetCurrent() * 0.2f;
        fSneak += pTarget->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    }
    fSneak += g_pWorldController->GetFloatGameSetting(GMST_fSneakBootMult) * pTarget->GetBootsWeight();
    float fDistanceBase = g_pWorldController->GetFloatGameSetting(GMST_fSneakDistanceBase);
    float fDistanceMult = g_pWorldController->GetFloatGameSetting(GMST_fSneakDistanceMultiplier);
    float fDistance = GetDistance(pTarget->GetReferencePosition(), pActor->GetReferencePosition());
    if (fDistanceMult >= 1.0f) ReportWarning("Sneak Multiplier Invalid %.2f should be less than 1.0", fDistanceMult);
    float fHidden = pTarget->GetFatigueTerm() * ((fDistance * fDistanceMult + fDistanceBase) * fSneak);
    fSneak = pTarget->m_aiEffectAttributes[EFFECT_ATTRIBUTE_CHAMELEON] + fHidden;
    if (pTarget->m_aiEffectAttributes[EFFECT_ATTRIBUTE_INVISIBILITY]) fSneak += 100.0f;

    float fNotice = pActor->GetSkillValue(SKILL_SNEAK);
    fNotice += pActor->m_akAttributes[ATTRIBUTE_AGILITY].GetCurrent() * 0.2f;
    fNotice += pActor->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    int iBlind = pActor->m_aiEffectAttributes[EFFECT_ATTRIBUTE_BLIND];
    // Without the outer parentheses VC6 multiplies by the fatigue term first.
    fNotice = ((fNotice - iBlind) * fView) * pActor->GetFatigueTerm();

    bool bDetected = true;
    float fChance = fSneak - fNotice;
    int iRoll = TES3_Rand(false) % 100;
    if (iRoll < fChance) bDetected = false;
    if ((g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_COMBAT_STATS)
        && m_pMobilePlayer->GetMovementBit(MOVEMENT_BIT_SNEAKING)) {
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        sprintf(pcBuffer, "Sneak: %s (%.0f) vs. %s (%.0f). roll %i(%.1f) (%s)", GetID(pTarget), fSneak, GetID(pActor), fNotice,
            iRoll, fChance, bDetected ? "fail" : "success");
        UI_PrintConsoleLine(pcBuffer, false);
    }
    if (bDetected) {
        pActor->m_uiActorFlags &= ~MOBILE_FLAG_PLAYER_HIDDEN;
        pActor->m_uiActorFlags |= MOBILE_FLAG_PLAYER_DETECTED;
    } else {
        pActor->m_uiActorFlags &= ~MOBILE_FLAG_PLAYER_DETECTED;
        pActor->m_uiActorFlags |= MOBILE_FLAG_PLAYER_HIDDEN;
    }
    return bDetected;
}
