// MobileActor: answering the player's crimes.
#include <stdlib.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/attack_state.h>
#include <game/combat_session.h>
#include <game/crime_event.h>
#include <game/faction.h>
#include <game/mobile.h>
#include <game/player_bounty.h>
#include <game/reference.h>
#include <game/world_controller.h>

// Game settings only this function uses.
enum {
    GMST_iDispAttackMod = 0x46F,
    GMST_fDispPickPocketMod = 0x473,
    GMST_fDispAttacking = 0x475,
    GMST_fDispStealing = 0x476,
    GMST_iDispTresspass = 0x477,
    GMST_iDispKilling = 0x478,
    GMST_iFightAttack = 0x49C,
    GMST_iFightAttacking = 0x49D,
    GMST_fFightDispMult = 0x4A1,
    GMST_fFightStealing = 0x4A2,
    GMST_iFightPickpocket = 0x4A3,
    GMST_iFightTrespass = 0x4A4,
    GMST_iFightKilling = 0x4A5
};

const int VOICE_THIEF = 3;
#define FACING_SCALE 5119.0f

// When the last crime was that anyone reacted to, and whether it has been
// reported. Working names.
extern float g_fLastCrimeTimestamp;   // 0x007cfda8
extern bool g_bLastCrimeReported;     // 0x007cfdac

float GetPointDistance(const NiPoint3* pFirst, const NiPoint3* pSecond);      // 0x0053ad70
float GetHeightDifference(const NiPoint3* pFirst, const NiPoint3* pSecond);   // 0x0053adb0

// Accessors that the original inlines. Working names.
static inline int GetFightChange(ActionData& kData) { return kData.m_sFightAttrCombatChange; }
static inline int GetDispositionChange(ActionData& kData) { return kData.m_sDispositionCombatChange; }
static inline void SetFightChange(ActionData& kData, short sChange) { kData.m_sFightAttrCombatChange = sChange; }
static inline void SetDispositionChange(ActionData& kData, short sChange) { kData.m_sDispositionCombatChange = sChange; }
static inline void SetReturnStage(MobileActor* pActor, int iStage) { pActor->m_cReturnStage = iStage; }
static inline void SetGreetDuration(MobileActor* pActor, short sDuration) { pActor->m_sGreetDuration = sDuration; }
// ActionData::SetTarget, inline.
static inline void SetTarget(ActionData& kData, MobileActor* pTarget) {
    if (pTarget) kData.m_pTarget = pTarget;
    else kData.m_pTarget = 0;
}

void MobileActor::RespondToCrime(MobileActor* pCriminal, int iBountyLimit, bool bAttack) {
    if (pCriminal && pCriminal == g_pWorldController->GetMobilePlayer()) {
        m_cReturnStage = COMBAT_RETURN_NONE;
        int iBounty = ((MobilePlayer*)pCriminal)->m_pBounty->GetValueByName("bounty");
        if (!bAttack && (!iBounty || iBounty >= iBountyLimit)) {
            AlertAlliesAgainst(this, pCriminal);
        } else {
            pCriminal->GetTargetActorList()->AddUnique(this);
            m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_ALARMED;
        }
    } else {
        m_cReturnStage = COMBAT_RETURN_START;
    }
}

int PlayerBounty::GetValueByName(const char* pcName) {
    std::string kName(pcName);
    return GetValue(kName);
}

// The victim of the crime and its witnesses like the player less for it and get
// readier to fight. One that is alarmed enough reports it, and a guard then goes
// after the player. The event is a witness reaction: m_pCriminal is the crime's
// victim here and m_pVictim the player.
void MobileActor::ReactToCrime(CrimeEvent kCrime) {   // 0x00530fb0
    if (m_cActorType == ACTOR_TYPE_CREATURE || GetActorBit(MOBILE_BIT_COMMANDED) || !IsNotKnockedDownOrOut()) return;
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    if (!pPlayer) return;
    MobileActor* pPlayerActor = (MobileActor*)g_pWorldController->GetMobilePlayer();
    if (kCrime.m_pVictim != pPlayerActor || pPlayerActor->GetFriendlyActorList()->Contains(this)) return;
    if (g_fLastCrimeTimestamp != kCrime.m_fTimestamp) {
        g_fLastCrimeTimestamp = kCrime.m_fTimestamp;
        g_bLastCrimeReported = false;
        pPlayer->m_bBountySuspended = false;
    }
    if (m_kActionData.m_fLastWitnessedCrimeTimestamp == kCrime.m_fTimestamp) return;
    m_kActionData.m_fLastWitnessedCrimeTimestamp = kCrime.m_fTimestamp;

    // The first crime since the last peace: remembers where the actor was.
    if (!GetActorBit(20)) {
        if (!m_cReturnStage && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD
            && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING) {
            int iBehavior = m_kActionData.m_cAIBehaviorState;
            if (iBehavior != AI_BEHAVIOR_PURSUE && iBehavior != AI_BEHAVIOR_ATTACK && iBehavior != AI_BEHAVIOR_ALARMED
                && iBehavior != AI_BEHAVIOR_FLEE && iBehavior != AI_BEHAVIOR_FORCED_CAST) {
                m_kActionData.m_kLastPositionBeforeCombat.x = m_pReference->m_kPosition.x;
                m_kActionData.m_kLastPositionBeforeCombat.y = m_pReference->m_kPosition.y;
                m_kActionData.m_kLastPositionBeforeCombat.z = m_pReference->m_kPosition.z;
                m_kActionData.SetFacingBeforeCombat((short)(GetFacing() * FACING_SCALE));
                m_kActionBeforeCombat = m_kActionData;
            }
        }
        m_uiActorFlags |= 0x100000;
        SetFriendsState224(2);
    }

    float fDisposition = 0.0f;
    float fFight = 0.0f;
    float fAlarm = GetAlarm() * 0.01f;
    if (kCrime.m_strBountyKey == "attack") {
        if (kCrime.m_pCriminal->GetVampire()) return;
        if (kCrime.m_pCriminal != this) {
            fDisposition = (float)g_pWorldController->GetGameSettingValue(GMST_iDispAttackMod);
            fFight = (float)g_pWorldController->GetGameSettingValue(GMST_iFightAttacking);
        } else {
            fDisposition = g_pWorldController->GetFloatGameSetting(GMST_fDispAttacking);
            fFight = (float)g_pWorldController->GetGameSettingValue(GMST_iFightAttack);
        }
    } else if (kCrime.m_strBountyKey == "theft") {
        if (!kCrime.m_iStolenValue) return;
        fDisposition = g_pWorldController->GetFloatGameSetting(GMST_fDispStealing) * kCrime.m_iStolenValue;
        fFight = g_pWorldController->GetFloatGameSetting(GMST_fFightStealing) * kCrime.m_iStolenValue;
    } else if (kCrime.m_strBountyKey == "pickpocket") {
        fDisposition = g_pWorldController->GetFloatGameSetting(GMST_fDispPickPocketMod);
        fFight = (float)g_pWorldController->GetGameSettingValue(GMST_iFightPickpocket);
        if (kCrime.m_pCriminal == this) {
            fFight = g_pWorldController->GetGameSettingValue(GMST_iFightPickpocket) * 4.0f;
            if (fAlarm <= 0.0f) fAlarm = 1.0f;
        }
    } else if (kCrime.m_strBountyKey == "trespass") {
        fDisposition = (float)g_pWorldController->GetGameSettingValue(GMST_iDispTresspass);
        fFight = (float)g_pWorldController->GetGameSettingValue(GMST_iFightTrespass);
    } else if (kCrime.m_strBountyKey == "killing") {
        if (kCrime.m_pCriminal->GetVampire()) return;
        // As in the original: reads the integer setting as a float.
        fDisposition = g_pWorldController->GetFloatGameSetting(GMST_iDispKilling);
        fFight = (float)g_pWorldController->GetGameSettingValue(GMST_iFightKilling);
    }

    NiPoint3 kPosition = *GetReferencePosition();
    NiPoint3 kPlayerPosition = *kCrime.m_pVictim->GetReferencePosition();
    float fDistance = GetPointDistance(&kPosition, &kPlayerPosition);
    if (GetMovementBit(MOVEMENT_BIT_FLYING) || GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
        fDistance -= GetHeightDifference(&kPosition, &kPlayerPosition);
    }
    bool bGuard = IsGuard();
    if (kCrime.m_pCriminal != this || bGuard) fDisposition *= fAlarm;
    fFight += (50.0f - fDisposition) * g_pWorldController->GetFloatGameSetting(GMST_fFightDispMult);
    float fDistanceBase = (float)g_pWorldController->GetGameSettingValue(GMST_iFightDistanceBase);
    fFight = (fFight + (fDistanceBase - g_pWorldController->GetFloatGameSetting(GMST_fFightDistanceMultiplier) * fDistance)) * fAlarm;
    if (GetFight() + fFight > 100.0f) fFight = 100.0f - GetFight();
    if (fFight < 0.0f) fFight = 0.0f;
    m_kActionData.m_sFightAttrCombatChange += (short)fFight;
    float fChange = (float)((MobileNPC*)this)->ModInstanceDisposition((int)fDisposition);
    if (kCrime.m_pCriminal != this || bGuard) m_kActionData.m_sDispositionCombatChange += (short)fChange;
    ModFight((int)fFight);

    if (((MobileNPC*)this)->GetDisposition() < 100 && CanSee(&kPosition, GetHeight(), &kPlayerPosition, kCrime.m_pVictim->GetHeight())
        && (kCrime.m_strBountyKey == "theft" || kCrime.m_strBountyKey == "pickpocket")) {
        PlayVoiceover(VOICE_THIEF);
        ClearFlag374(VOICE_THIEF);
    }

    if (m_iAlarm >= 100) {
        if (!g_bLastCrimeReported) {
            Faction* pFaction = kCrime.m_pVictimFaction;
            if (pFaction && pFaction->GetPlayerJoined() && !pFaction->GetPlayerExpelled()) {
                pFaction->SetPlayerExpelled(true);
            }
            // Nobody knows who the werewolf is.
            if (!pPlayer->GetFlagWerewolf() || g_pWorldController->GetMobilePlayer()->IsKnownWerewolf()) {
                pPlayer->m_pBounty->RecordCrime(kCrime.m_strBountyKey, 1, kCrime.m_iStolenValue);
            }
            g_bLastCrimeReported = true;
        }
        if (bGuard) {
            if (m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_ALARMED) return;
            GetAnimationController()->StopTurning();
            m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_IDLE;
            SetGreetDuration(this, 0);
            SetTarget(m_kActionData, kCrime.m_pVictim);
            kCrime.m_pVictim->GetTargetActorList()->AddUnique(this);
            m_kActionData.m_pStolenFromFactionOrNPC = (BaseObject*)kCrime.m_pStolenFrom;
            RespondToCrime(m_kActionData.GetTarget(), g_pWorldController->GetGameSettingValue(GMST_iCrimeThreshold), false);
            return;
        }
    }
    if (GetFight() >= 100) {
        GetAnimationController()->StopTurning();
        SetGreetDuration(this, 0);
        SetReturnStage(this, COMBAT_RETURN_NONE);
        AlertAlliesAgainst(this, kCrime.m_pVictim);
    } else {
        // Not enough for a fight: takes the changes back.
        ModFight(-GetFightChange(m_kActionData));
        if (kCrime.m_pCriminal != this) ((MobileNPC*)this)->ModInstanceDisposition(abs(GetDispositionChange(m_kActionData)));
        SetFightChange(m_kActionData, 0);
        SetDispositionChange(m_kActionData, 0);
    }
}
