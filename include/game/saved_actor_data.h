// What a save game keeps about an actor: the ACDT record.
#ifndef GAME_SAVED_ACTOR_DATA_H
#define GAME_SAVED_ACTOR_DATA_H

#include <mw/common.h>
#include <ni/NiPoint3.h>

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

#endif // GAME_SAVED_ACTOR_DATA_H
