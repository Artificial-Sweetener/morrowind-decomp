// MobileActor: taking back what a save game keeps about it (the ACDT record).
#include <game/mobile.h>
#include <game/player_detection.h>

extern float g_fMaxClampDrop;   // 0x007b1e18: how far down ClampWalking still puts an actor; working name

// Bits of SavedActorData::m_uiFlags. Those without a name in MobileActorFlag
// are numbered after it.
enum SavedActorFlag {
    SAVED_UNDERWATER = 0x1,
    SAVED_FALLING = 0x2,
    SAVED_TALKED_TO = 0x4,
    SAVED_WEAPON_DRAWN = 0x8,
    SAVED_SPELL_READIED = 0x10,
    SAVED_COMMANDED = 0x20,
    SAVED_IN_COMBAT = 0x40,
    SAVED_ATTACKED = 0x100,
    SAVED_NOT_LOOKED_FOR = 0x200,     // PlayerDetection; neither bit when hidden
    SAVED_STUNTED_MAGICKA = 0x400,
    SAVED_BIT_19 = 0x800,        // written but not read back
    SAVED_PLAYER_DETECTED = 0x1000,
    SAVED_BIT_20 = 0x2000,
    SAVED_IDLE_ANIM = 0x4000,
    SAVED_WEREWOLF = 0x8000
};

struct SavedStatistic {
    float m_fCurrent;
    float m_fBase;
};

struct SavedActorData {
    NiPoint3 m_kVelocity;                  // +0x00
    unsigned int m_uiFlags;                // +0x0C (SavedActorFlag)
    float m_fHoldBreathTime;               // +0x10: g_fMaxClampDrop unless underwater
    NiPoint3 m_kTurnTarget;                // +0x14
    unsigned int m_uiReadiedAmmoCount;     // +0x20
    int m_iFriendsState;                   // +0x24
    SavedStatistic m_kHealth;              // +0x28
    SavedStatistic m_kFatigue;             // +0x30
    SavedStatistic m_kMagicka;             // +0x38
    SavedStatistic m_kMagickaMultiplier;   // +0x40
    SavedStatistic m_kEncumbrance;         // +0x48
    SavedStatistic m_akAttributes[8];      // +0x50
    int m_aiEffectAttributes[28];          // +0x90: with fight, flee, hello and alarm
    int m_iBarterGold;                     // +0x100
    short m_sCorpseHourstamp;              // +0x104
    char m_cReturnStage;                   // +0x106
};
MW_ASSERT_SIZE(SavedActorData, 0x108);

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
