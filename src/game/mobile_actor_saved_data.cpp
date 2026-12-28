// MobileActor: taking back what a save game keeps about it (the ACDT record).
#include <game/mobile.h>
#include <game/player_detection.h>
#include <game/saved_actor_data.h>

extern float g_fMaxClampDrop;   // 0x007b1e18: how far down ClampWalking still puts an actor; working name

static inline void SetFriendsState(MobileActor* pActor, int iState) { pActor->m_cUnknown224 = iState; }

static inline void Restore(Statistic& rkStatistic, const SavedStatistic& kSaved) {
    rkStatistic.SetBase(kSaved.m_fBase);
    rkStatistic.SetCurrentCapped(kSaved.m_fCurrent, false);
}

void MobileActor::LoadActorData(const void* pSaved) {   // 0x005213c0
    const SavedActorData* pData = (const SavedActorData*)pSaved;
    if (!pData) return;
    unsigned int uiFlags = 0;
    if (pData->m_uiFlags & SAVED_UNDERWATER) {
        uiFlags = MOBILE_FLAG_UNDERWATER;
        m_fHoldBreathTime = pData->m_fHoldBreathTime;
    } else {
        // Save writes this collision setting there for an actor that is not underwater.
        g_fMaxClampDrop = pData->m_fHoldBreathTime;
    }
    if (pData->m_uiFlags & SAVED_FALLING) MobileObject::JumpingFalling(true);
    if (pData->m_uiFlags & SAVED_TALKED_TO) uiFlags |= MOBILE_FLAG_TALKED_TO;
    if (pData->m_uiFlags & SAVED_WEAPON_DRAWN) uiFlags |= MOBILE_FLAG_WEAPON_DRAWN;
    if (pData->m_uiFlags & SAVED_SPELL_READIED) uiFlags |= MOBILE_FLAG_SPELL_READIED;
    if (pData->m_uiFlags & SAVED_COMMANDED) uiFlags |= MOBILE_FLAG_COMMANDED;
    if (pData->m_uiFlags & SAVED_IN_COMBAT) uiFlags |= MOBILE_FLAG_IN_COMBAT;
    if (pData->m_uiFlags & SAVED_ATTACKED) uiFlags |= MOBILE_FLAG_ATTACKED;
    if (pData->m_uiFlags & SAVED_STUNTED_MAGICKA) uiFlags |= MOBILE_FLAG_STUNTED_MAGICKA;
    if (pData->m_uiFlags & SAVED_BIT_20) uiFlags |= 0x100000;
    if (pData->m_uiFlags & SAVED_IDLE_ANIM) uiFlags |= MOBILE_FLAG_IDLE_ANIM;
    if (pData->m_uiFlags & SAVED_WEREWOLF) uiFlags |= MOBILE_FLAG_WEREWOLF;
    short sDetection = PLAYER_HIDDEN;
    if (pData->m_uiFlags & SAVED_NOT_LOOKED_FOR) sDetection = PLAYER_NOT_LOOKED_FOR;
    else if (pData->m_uiFlags & SAVED_PLAYER_DETECTED) sDetection = PLAYER_DETECTED;
    SetPlayerDetection(this, sDetection);
    m_uiActorFlags |= uiFlags;
    *(NiPoint3*)m_afVelocity = pData->m_kVelocity;
    m_sReadiedAmmoCount = (short)pData->m_uiReadiedAmmoCount;
    Restore(m_kHealth, pData->m_kHealth);
    Restore(m_kFatigue, pData->m_kFatigue);
    Restore(m_kMagicka, pData->m_kMagicka);
    Restore(m_kMagickaMultiplier, pData->m_kMagickaMultiplier);
    Restore(m_kEncumbrance, pData->m_kEncumbrance);
    m_iBarterGold = pData->m_iBarterGold;
    m_sCorpseHourstamp = pData->m_sCorpseHourstamp;
    m_cReturnStage = pData->m_cReturnStage;
    int i;
    for (i = 0; i < 8; i++) Restore(m_akAttributes[i], pData->m_akAttributes[i]);
    for (i = 0; i < 28; i++) m_aiEffectAttributes[i] = pData->m_aiEffectAttributes[i];
    m_kTurnTarget = pData->m_kTurnTarget;
    SetFriendsState(this, pData->m_iFriendsState);
    CalcDerivedStats(0);
    m_uiActorFlags |= MOBILE_FLAG_STATS_LOADED;
}
