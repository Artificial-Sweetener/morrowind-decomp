// Magic in effect: one MagicSourceInstance per cast (MWSE layout), looked up by
// serial number through the MagicInstanceController.
#ifndef GAME_MAGIC_INSTANCE_H
#define GAME_MAGIC_INSTANCE_H

#include <game/actor.h>
#include <game/magic.h>
#include <game/tree_map.h>
#include <ni/NiTMap.h>

struct Collision;
struct MagicEffectInstance;
class ItemData;
class MobileProjectile;
class MobileActor;

// One effect's instances, by the object id of their target (MWSE).
typedef NiTMapBase<const char*, MagicEffectInstance> MagicEffectMap;

// How far a cast is (MWSE MagicSourceInstance.state).
struct MagicInstanceStateBlock {
    float m_fTimeCastBegin;                 // +0x00: the game time the cast began, 0 before (MWSE timestampCastBegin)
    int m_iState;                           // +0x04
};

class MagicSourceInstance : public BaseObject {
public:
    MagicSourceInstance();                       // 0x00512190
    MagicSourceInstance(Reference* pCaster, EquipmentStack* pStack, MagicSourceCombo* pCombo);   // 0x005122c0
    virtual ~MagicSourceInstance();
    void ProjectileHit(Collision* pCollision);   // 0x005175c0
    bool SpellHit(Reference* pHitReference, int iEffectIndex);   // 0x00516d90 (MWSE spellHit)
    // A spell absorbed by Spell Absorption: the caster's magicka cost (or the
    // enchantment's charge cost) goes to the absorbing actor's magicka.
    void OnAbsorbedMagic(MobileActor* pMobile);  // 0x00519900
    void Retire();                               // 0x005127e0 (MWSE retire)
    void ReleaseProjectile();                    // 0x00516d00: working name; it is about to be deleted
    void Process(float fDeltaTime);              // 0x00514380 (MWSE process)
    // A touch spell reaching what it was aimed at, and whoever stands in its area.
    // True when the player was hit. Working name.
    bool TouchHit(Collision* pCollision);        // 0x00517b40
    // The glow on the caster's hands, one per effect. Working names.
    void ShowHandVFX(int iEffectIndex);          // 0x00512c10
    void RemoveHandVFX();                        // 0x00512fe0
    // The magnitude of effect iIndex's first instance; 0 for an effect
    // without one. MWSE name.
    int GetMagnitudeForIndex(int iIndex);        // 0x00518380
    void RetireEffectsOnReference(Reference* pReference);   // 0x00512940 (MWSE retireEffectsOnReference)
    MagicSourceCombo* GetSourceCombo() { return &m_kSourceCombo; }   // 0x0050fc20 out of line
    MagicInstanceStateBlock* GetStateBlock() { return &m_kStateBlock; }   // 0x0050fc10 out of line
    float m_fOverrideCastChance;            // +0x10
    Reference* m_pTarget;                   // +0x14
    bool m_bBypassResistances;              // +0x18
    char m_pad19[3];
    MagicEffectMap m_aEffects[8];           // +0x1C: each effect's instances
    MobileProjectile* m_pMagicProjectile;   // +0x9C
    MagicSourceCombo m_kSourceCombo;        // +0xA0
    unsigned int m_uiSerialNumber;          // +0xA8
    int m_iUnknownAC;                       // +0xAC
    MagicInstanceStateBlock m_kStateBlock;  // +0xB0
    Reference* m_pCaster;                   // +0xB8
    EquipmentStack m_kCastingItem;          // +0xBC: the item cast from, if any
    // Per effect: the time since a detect effect last refreshed its map
    // markers. Working name.
    float m_afDetectTimers[8];              // +0xC4
    char m_acMagicID[32];                   // +0xE4 (MWSE)
    Sound* m_apSoundEffects[8];             // +0x104: one per effect (MWSE)
    int m_iCountOnTargetVFX;                // +0x124 (MWSE)
};
MW_ASSERT_SIZE(MagicSourceInstance, 0x128);
MW_ASSERT_OFFSET(MagicSourceInstance, m_apSoundEffects, 0x104);
MW_ASSERT_OFFSET(MagicSourceInstance, m_afDetectTimers, 0xC4);
MW_ASSERT_OFFSET(MagicSourceInstance, m_kSourceCombo, 0xA0);
MW_ASSERT_OFFSET(MagicSourceInstance, m_uiSerialNumber, 0xA8);

class MagicInstanceController {
public:
    MagicInstanceController();                                 // 0x00453e40
    ~MagicInstanceController();                                // 0x00454220
    // Working names, except where MWSE has one.
    void Save(TES3File* pFile);                                // 0x004544e0: the SPLM record
    void Load(TES3File* pFile);                                // 0x004545b0
    void AddInstance(MagicSourceInstance* pSource);            // 0x004546c0: a loaded one

    MagicSourceInstance* GetInstanceFromSerial(unsigned int uiSerial);   // 0x004553b0
    // These three give the serial of the first cast there is, or of the one after
    // uiPrevious; 0 when there is none.
    unsigned int GetSerialForReference(Reference* pCaster, unsigned int uiPrevious);    // 0x00455410
    unsigned int GetSerialForItem(ItemData* pItemData, unsigned int uiPrevious);        // 0x004554e0
    unsigned int GetSerialForTarget(MobileActor* pTarget, unsigned int uiPrevious);     // 0x004555b0

    // Casts a spell, or an item's enchantment, and returns the serial of the cast;
    // 0 when it fails. MWSE name.
    unsigned int ActivateSpell(Reference* pCaster, EquipmentStack* pStack, MagicSourceCombo* pCombo);   // 0x00454a60
    // Casts a spell found by its id, with a set chance to succeed.
    unsigned int CastSpellByID(Reference* pCaster, const char* pcSpellID, float fOverrideCastChance, Reference* pTarget);   // 0x00454930

    void ProcessInstances(float fDeltaTime);                   // 0x00455290
    void ProcessHour();                                        // 0x00455240: an hour of rest or travel
    void RetireAll();                                          // 0x00455a80

    void RetireItemConstantEffect(ItemData* pItemData);        // 0x00454df0
    void RetireMagicCastedByActor(Reference* pActor);          // 0x00454ec0 (MWSE)
    // Ends the magic at work on a reference, whoever cast it.
    void RetireMagicOnReference(Reference* pReference);        // 0x00454f90
    void RetireMagicBySerial(unsigned int uiSerial);           // 0x00455070 (MWSE)
    // Ends the casts of spells and powers pCaster has not finished. MWSE name.
    void InterruptCasting(Reference* pCaster);                 // 0x00455610
    // Ends the magic on the reference from spells of one cast type, each with
    // uiChance percent. MWSE name.
    void ClearSpellEffect(Reference* pReference, int iCastType, unsigned int uiChance, bool bRemoveSpell);   // 0x004556c0
    void RemoveSpellsByEffect(Reference* pReference, int iEffectID, unsigned int uiChance);   // 0x00455880 (MWSE)
    void SetWorldSpellRoot(NiNode* pRoot) { m_pWorldSpellRoot = pRoot; }

    typedef std::map<unsigned int, MagicSourceInstance*> SerialMap;
    typedef std::map<ItemData*, unsigned int> ItemMap;
    typedef std::multimap<Reference*, unsigned int> CasterMap;

    NiNode* m_pWorldSpellRoot;              // +0x00
    bool m_bFlagNoProcess;                  // +0x04
    char m_pad05[3];
    SerialMap m_mapSerialToInstance;        // +0x08
    ItemMap m_mapItemDataToSerial;          // +0x18
    // A reference can have several casts in flight.
    CasterMap m_mapReferenceToSerial;       // +0x28
};
MW_ASSERT_OFFSET(MagicInstanceController, m_mapSerialToInstance, 0x08);
MW_ASSERT_SIZE(MagicInstanceController, 0x38);

#endif // GAME_MAGIC_INSTANCE_H
