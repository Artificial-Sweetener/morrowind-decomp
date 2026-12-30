// TES3::AnimationData: an actor's animation state (MWSE layout; MWSE's
// offsets for the timings are inconsistent, the ones here are the ones the
// code uses).
#ifndef GAME_ANIMATION_DATA_H
#define GAME_ANIMATION_DATA_H

#include <mw/common.h>
#include <game/anim_group.h>
#include <game/animation_group.h>
#include <game/ni_point2.h>
#include <ni/NiPoint3.h>
#include <ni/NiNode.h>

class KeyframeManager;
class KeyframeSequence;
struct KeyframeDefinition;

// The parts of the body that animate on their own.
enum { ANIM_PART_LOWER_BODY, ANIM_PART_UPPER_BODY, ANIM_PART_LEFT_ARM, ANIM_PART_COUNT };

// Where keyframes come from; the names are those of their sequences.
enum { ANIM_LAYER_SPECIAL, ANIM_LAYER_FEMALE_BASE, ANIM_LAYER_MALE_BASE, ANIM_LAYER_COUNT };

// How to start a group that is not an attack: after the one that is playing, at
// once, or at once from the start of its loop. Weapons and spells have other
// values: for taking one out and putting it away, and for each way of attacking
// or casting. The last one leaves alone what is playing.
enum {
    ANIM_START_QUEUED = 0,
    ANIM_START_AT_ONCE = 1,
    ANIM_START_AT_ONCE_LOOP = 2,
    ANIM_START_EQUIP = 3,
    ANIM_START_UNEQUIP = 4,
    ANIM_START_SLASH = 5,
    ANIM_START_CHOP = 6,
    ANIM_START_THRUST = 7,
    ANIM_START_SPELL_SELF = 9,
    ANIM_START_SPELL_TOUCH = 10,
    ANIM_START_SPELL_TARGET = 11,
    ANIM_START_KEEP = 8
};

// The actions of a group, by number: which ones it has depends on its kind (see
// g_aapcAnimationActionNames, where the names are from). First those of a group that
// is not an attack; one that plays once has only the first two.
enum {
    ANIM_ACTION_START = 0,
    ANIM_ACTION_STOP = 1,
    ANIM_ACTION_LOOP_START = 2,
    ANIM_ACTION_LOOP_STOP = 3
};

// The actions that a part of an attack starts with.
enum {
    ANIM_ACTION_UNEQUIP_START = 3,         // weapons, lockpicks and spells
    ANIM_ACTION_SHOOT_START = 6,
    ANIM_ACTION_PICK_PROBE_START = 6,
    ANIM_ACTION_SPELL_SELF_START = 6,
    ANIM_ACTION_SPELL_TOUCH_START = 9,
    ANIM_ACTION_SPELL_TARGET_START = 12,
    ANIM_ACTION_SLASH_START = 6,
    ANIM_ACTION_CHOP_START = 17,
    ANIM_ACTION_THRUST_START = 28
};

// The actions of drawing a bow, a crossbow or a throwing weapon and letting go.
enum {
    ANIM_ACTION_SHOOT_ATTACH = 7,
    ANIM_ACTION_SHOOT_MIN_ATTACK = 8,
    ANIM_ACTION_SHOOT_RELEASE = 11,
    ANIM_ACTION_SHOOT_FOLLOW_START = 12
};

// The actions that end a part of an attack: the group stops there.
enum {
    ANIM_ACTION_CREATURE_STOP = 2,
    ANIM_ACTION_BLOCK_STOP = 2,
    ANIM_ACTION_EQUIP_STOP = 2,            // weapons, lockpicks and spells
    ANIM_ACTION_UNEQUIP_STOP = 5,
    ANIM_ACTION_PICK_PROBE_STOP = 7,
    ANIM_ACTION_SPELL_SELF_STOP = 8,
    ANIM_ACTION_SPELL_TOUCH_STOP = 11,
    ANIM_ACTION_SPELL_TARGET_STOP = 14,
    ANIM_ACTION_SHOOT_FOLLOW_STOP = 14,
    ANIM_ACTION_SLASH_SMALL_FOLLOW_STOP = 12,
    ANIM_ACTION_SLASH_MEDIUM_FOLLOW_STOP = 14,
    ANIM_ACTION_SLASH_LARGE_FOLLOW_STOP = 16,
    ANIM_ACTION_CHOP_SMALL_FOLLOW_STOP = 23,
    ANIM_ACTION_CHOP_MEDIUM_FOLLOW_STOP = 25,
    ANIM_ACTION_CHOP_LARGE_FOLLOW_STOP = 27,
    ANIM_ACTION_THRUST_SMALL_FOLLOW_STOP = 34,
    ANIM_ACTION_THRUST_MEDIUM_FOLLOW_STOP = 36,
    ANIM_ACTION_THRUST_LARGE_FOLLOW_STOP = 38
};

// m_uiFlags: the parts whose time does not move on in this frame, because their group
// has just started, or all of them, once the frame is done. Working names.
enum {
    ANIM_FLAG_LOWER_BODY = 1,
    ANIM_FLAG_UPPER_BODY = 2,
    ANIM_FLAG_LEFT_ARM = 4,
    ANIM_FLAG_ALL = 0xFFFF
};

// The head's model has keyframes for talking and for blinking, one after the
// other, between text keys.
enum { HEAD_MORPH_TALK, HEAD_MORPH_BLINK };
struct HeadMorph {
    float m_fStartTime;
    float m_fEndTime;
};

class AnimationData {
public:
    AnimationData();                         // 0x0046b7a0
    ~AnimationData();                        // 0x0046b830

    // Sets the model, finds its bones and adds the keyframes of one layer (see
    // SetLayerKeyframes). False if the layer has some already. Working name.
    bool SetActorNode(KeyframeDefinition* pKeyframes, NiNode* pActorNode, bool bByPart, int iLayer);   // 0x0046b950
    // Splits the keyframes by body part if bByPart. MWSE name.
    bool SetLayerKeyframes(KeyframeDefinition* pKeyframes, int iLayer, bool bByPart);   // 0x0046ba30
    // False if a part has no keyframes. Working name.
    bool SplitSequence(KeyframeSequence** apSequences, int iLayer);   // 0x0046bb50
    // Moves the movement of the root bone to a node of its own. The name is from
    // its warning.
    void MakeInPlace(KeyframeSequence* pSequence);   // 0x0046bd50
    // Adds a list of groups, all from one layer, with their sounds in order. MWSE name.
    void MergeAnimGroups(AnimationGroup* pGroup, int iLayer);   // 0x004708d0
    void CalculateRootTravelDistance(unsigned char ucGroup);     // 0x0046fd80: working name
    // The model of the head, whose shapes talk and blink. MWSE name.
    void SetHeadNode(NiNode* pHead);         // 0x004704b0

    // The time of one of the group's actions, in seconds. Working name.
    float GetActionTiming(unsigned char ucGroup, int iAction);   // 0x00470a70
    // iStartFlag is ANIM_START_* for a group that is not an attack, else the
    // step of the attack. MWSE name.
    void PlayAnimationGroupForIndex(unsigned char ucGroup, int iBodyPart, int iStartFlag, int iLoopCount);   // 0x00470ae0
    // Working names for the next four. Starts a group on one part of the body
    // at a point of its timing; iAction is -1 for one that has no actions.
    void StartGroupAt(unsigned char ucGroup, int iAction, float fTiming, int iBodyPart);   // 0x00471a40
    // Starts the current group of a body part.
    void StartCurrentGroup(int iBodyPart, int iStep);   // 0x00470df0
    // Poses the model after a group starts on the lower body, in step with the
    // upper body if that has the same one.
    void PoseLowerBody(unsigned char ucGroup, int iBodyPart, int iStartFlag);   // 0x00470d40
    // One frame of the actor's animations. With an fTiming other than -1 it only poses
    // the model at that time, with the left arm fLeftArmOffset seconds ahead.
    // bUpdateAll brings the whole model up to date, not just its controllers.
    void Update(class Reference* pReference, float fDeltaTime, float fTiming, float fLeftArmOffset, bool bUpdateAll);   // 0x0046c860
    // Brings the model up to date after the frame's Update, with the spine turned to
    // where a bow aims and the head to whom it looks at. Working name.
    void UpdatePose(bool bUpdateControllers);   // 0x0046e970
    void UpdateGroupSound(Reference* pReference, bool bPlaySounds, int iBodyPart);   // 0x0046f4e0: working name
    // Turns the head of pReference, whose animation this is, to pTarget (MWSE).
    void HeadTracking(Reference* pReference, Reference* pTarget);   // 0x0046f910
    void SetSpineAngle(float fAngle);        // 0x0046fd70: folded setter
    bool HasAnimGroupLayer(unsigned char ucGroup);   // 0x00470a50: working name

    // Adds how far the root bone moved from *pPosition, unless
    // bPositionOnly, and sets *pPosition to where it is. MWSE name.
    void UpdateMovementDelta(float fTiming, NiPoint3* pPosition, bool bPositionOnly);   // 0x00470320
    // How far the animation moved the actor; turned with the model if
    // bRotate, and without the height if bFlat. False without a model.
    bool GetMovementDelta(NiPoint3* pResult, bool bRotate, bool bFlat);   // 0x00470400: working name

    float GetMovementSpeed() { return m_fMovementSpeed; }
    float GetWeaponSpeed() { return m_fWeaponSpeed; }
    unsigned char GetCurrentGroup(int iBodyPart) { return m_acCurrentAnimGroup[iBodyPart]; }
    float GetLipsyncLevel();                 // 0x0050f560: m_fLipsyncLevel
    // -1 stops lip movement.
    void SetLipsyncLevel(float fLevel);      // 0x004706a0
    // Poses the head at fPhase (0-1) of HEAD_MORPH_*. Working name.
    void SetHeadMorphPhase(int iMorph, float fPhase);   // 0x00470700
    // Moves the lips by the lipsync level, or blinks from time to time. Working
    // name.
    void UpdateHeadMorph();                  // 0x00470780

    void AddFlags(unsigned int uiFlags);     // 0x0046c850: m_uiFlags |= uiFlags

    NiNode* m_pActorNode;                    // +0x000
    NiPointer<NiNode> m_spMovementRootNode;  // +0x004
    NiPoint3 m_kPositionDeltaMovementRoot;   // +0x008
    NiNode* m_pSpine1Node;                   // +0x014
    NiNode* m_pSpine2Node;                   // +0x018
    float m_fSpineAngle;                     // +0x01C
    NiNode* m_pHeadNode;                     // +0x020
    // Around the X and the Z axis, in radians.
    NiPoint2 m_kHeadLookTargetAngle;         // +0x024
    NiPoint2 m_kHeadLookAngle;               // +0x02C
    float m_fHeadLookClosestDistance;        // +0x034
    signed char m_acCurrentAnimGroup[3];     // +0x038: by ANIM_PART_*; -1 for none
    int m_aiCurrentActionIndices[3];         // +0x03C
    int m_aiLoopCounts[3];                   // +0x048
    unsigned int m_uiFlags;                  // +0x054
    float m_afTiming[3];                     // +0x058
    float m_fDeltaTime;                      // +0x064
    AnimationGroup* m_apAnimationGroups[ANIM_GROUP_COUNT];   // +0x068
    KeyframeManager* m_pKeyframeManager;     // +0x2C0
    KeyframeSequence* m_apKeyframeLayers[ANIM_LAYER_COUNT][ANIM_PART_COUNT];   // +0x2C4
    NiAVObject* m_pHeadGeometry;             // +0x2E8
    float m_fLipsyncLevel;                   // +0x2EC
    float m_fTimeToNextBlink;                // +0x2F0
    float m_fHeadMorphTiming;                // +0x2F4
    HeadMorph m_akHeadMorphs[2];             // +0x2F8: by HEAD_MORPH_*
    int m_aiCurrentAnimGroupLayer[3];        // +0x308
    signed char m_acAnimGroupLayers[ANIM_GROUP_COUNT];   // +0x314: the ANIM_LAYER_* each group is in, or -1
    short m_asApproxRootTravelDistances[150];        // +0x3AA
    unsigned short m_usPatchedCastSpeed;     // +0x4D6
    float m_fMovementSpeed;                  // +0x4D8
    float m_fWeaponSpeed;                    // +0x4DC
    int m_aiCurrentSoundGenIndices[3];       // +0x4E0
    unsigned char m_aucAnimGroupSoundGenCounts[150];   // +0x4EC
    AnimationGroup::SoundGenKey** m_appAnimGroupSoundGens[ANIM_GROUP_COUNT];   // +0x584
    unsigned char m_ucNextAnimGroup;         // +0x7DC
    int m_iNextLoopCounts;                   // +0x7E0
};
MW_ASSERT_OFFSET(AnimationData, m_fLipsyncLevel, 0x2EC);
MW_ASSERT_OFFSET(AnimationData, m_acAnimGroupLayers, 0x314);
MW_ASSERT_OFFSET(AnimationData, m_fMovementSpeed, 0x4D8);
MW_ASSERT_OFFSET(AnimationData, m_ucNextAnimGroup, 0x7DC);
MW_ASSERT_SIZE(AnimationData, 0x7E4);

#endif // GAME_ANIMATION_DATA_H
