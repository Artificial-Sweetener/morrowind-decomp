// MobilePlayer: what a new player starts with.
#include <string.h>
#include <windows.h>
#include <game/data_handler.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/player_bounty.h>
#include <game/world_controller.h>

#define INI_FILE ".\\Morrowind.ini"

extern int g_aiPendingQuickKeys[4];             // 0x007d5598: ACTION_QUICK_* or 0
extern bool g_bOptionJoystickXTurns;            // 0x007d16dc
// DirectInput axes, as numbered in the ini file. Working names.
extern unsigned char g_ucJoystickLookUpDown;    // 0x007b2180
extern unsigned char g_ucJoystickLookLeftRight; // 0x007b2181

MobilePlayer::MobilePlayer() : MobileNPC(0) {   // 0x00565b80
    m_bControlsDisabled = false;
    m_bJumpingDisabled = false;
    m_bMouseLookDisabled = false;
    m_bVanityDisabled = false;
    m_bAttackDisabled = false;
    m_bMagicDisabled = false;
    m_bWeaponReady = false;
    m_bCastReady = false;
    m_bViewSwitchDisabled = false;
    m_pFirstPersonReference = 0;
    m_pFirstPerson = 0;
    m_pReference = 0;
    m_fArmFollowTimer = 0.0f;
    memset(m_afSkillProgress, 0, sizeof(m_afSkillProgress));
    m_cActorType = ACTOR_TYPE_PLAYER;
    m_pBirthsign = 0;
    m_iInactivityTime = 0;
    m_pKnownWerewolf = 0;
    m_kMagickaMultiplier.SetBaseAndCurrent(g_pWorldController->GetFloatGameSetting(GMST_fPCbaseMagickaMult));
    m_kObjectType.m_iType = 'PCAM';
    m_uiActorFlags &= ~MOBILE_FLAG_COMMANDED;
    memset(m_aiLevelupPerAttributeCount, 0, sizeof(m_aiLevelupPerAttributeCount));
    memset(m_aiLevelupPerSpecialization, 0, sizeof(m_aiLevelupPerSpecialization));
    memset(g_aiPendingQuickKeys, 0, sizeof(g_aiPendingQuickKeys));
    m_pad5BF = 0;
    m_bSleeping = false;
    m_cUnknown5BA = 0;
    m_iRestHoursRemaining = 0;
    m_bWaiting = false;
    m_bInJail = false;
    m_pDialogueList = new IteratedList;
    m_bTraveling = false;
    for (int i = 0; i < 4; i++) m_apLastUsedApparatus[i] = 0;
    m_iLevelUpProgress = 0;
    m_bBountySuspended = false;
    m_acUnknown669[0] = 0;
    m_bAlwaysRun = false;
    m_bAutoRun = false;
    m_iLastUsedAmmoCount = 0;
    m_pBounty = new PlayerBounty;
    m_cUnknown5BC = 0;
    m_pMarkLocation = 0;
    m_iTelekinesis = 0;
    m_fNightEye = 0.0f;
    m_iDetectKeyDistance = 0;
    m_iDetectEnchantmentDistance = 0;
    m_iDetectAnimalDistance = 0;
    m_pfHumanStatsBackup = 0;

    m_pKnownWerewolf = g_pDataHandler->GetNonDynamicData()->FindGlobalVariable("PCKnownWerewolf");
    if (!m_pKnownWerewolf) {
        m_pKnownWerewolf = new GlobalVariable;
        strcpy(m_pKnownWerewolf->m_szName, "PCKnownWerewolf");
        m_pKnownWerewolf->SetFloatValue(0.0f);
        g_pDataHandler->GetNonDynamicData()->GetGlobals()->AddTail(m_pKnownWerewolf);
    }
    m_pClawMultiplier = g_pDataHandler->GetNonDynamicData()->FindGlobalVariable("WereWolfClawMult");
    if (!m_pClawMultiplier) {
        m_pClawMultiplier = new GlobalVariable;
        strcpy(m_pClawMultiplier->m_szName, "WereWolfClawMult");
        m_pClawMultiplier->SetFloatValue(1.0f);
        g_pDataHandler->GetNonDynamicData()->GetGlobals()->AddTail(m_pClawMultiplier);
    }

    m_bAlwaysRun = GetPrivateProfileIntA("General", "Always Run", 0, INI_FILE) != 0;
    g_bOptionJoystickXTurns = GetPrivateProfileIntA("General", "Joystick X Turns", 1, INI_FILE) == 1;
    g_ucJoystickLookUpDown = GetPrivateProfileIntA("General", "Joystick Look Up/Down", 6, INI_FILE);
    g_ucJoystickLookLeftRight = GetPrivateProfileIntA("General", "Joystick Look Left/Right", 3, INI_FILE);
    *(NiPoint3*)m_afLastPositionOfFogOfWarUpdate = NiPoint3::ZERO;
    m_pSavedAnimationState = 0;
}
