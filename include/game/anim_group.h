// Animation groups, as numbered in AnimationData (names from MWSE). Only those
// the code asks for by number so far.
#ifndef GAME_ANIM_GROUP_H
#define GAME_ANIM_GROUP_H

enum {
    ANIM_GROUP_IDLE = 0x00,
    ANIM_GROUP_IDLE_2 = 0x01,
    ANIM_GROUP_IDLE_9 = 0x08,
    ANIM_GROUP_IDLE_HAND_TO_HAND = 0x09,
    ANIM_GROUP_IDLE_ONE_HAND = 0x0A,
    ANIM_GROUP_IDLE_TWO_CLOSE = 0x0B,
    ANIM_GROUP_IDLE_TWO_WIDE = 0x0C,
    ANIM_GROUP_IDLE_SWIM = 0x0D,
    ANIM_GROUP_IDLE_SPELL = 0x0E,
    ANIM_GROUP_IDLE_CROSSBOW = 0x0F,
    ANIM_GROUP_IDLE_SNEAK = 0x10,
    ANIM_GROUP_IDLE_STORM = 0x11,
    ANIM_GROUP_TORCH = 0x12,
    ANIM_GROUP_HIT_1 = 0x13,
    ANIM_GROUP_SWIM_HIT_1 = 0x18,
    ANIM_GROUP_SWIM_HIT_3 = 0x1A,
    ANIM_GROUP_DEATH_1 = 0x1B,
    ANIM_GROUP_DEATH_2 = 0x1C,
    ANIM_GROUP_DEATH_3 = 0x1D,
    ANIM_GROUP_DEATH_4 = 0x1E,
    ANIM_GROUP_DEATH_5 = 0x1F,
    ANIM_GROUP_DEATH_KNOCK_DOWN = 0x20,
    ANIM_GROUP_DEATH_KNOCK_OUT = 0x21,
    ANIM_GROUP_KNOCK_DOWN = 0x22,
    ANIM_GROUP_KNOCK_OUT = 0x23,
    ANIM_GROUP_SWIM_DEATH = 0x24,
    ANIM_GROUP_SWIM_DEATH_2 = 0x25,
    ANIM_GROUP_SWIM_DEATH_3 = 0x26,
    ANIM_GROUP_SWIM_DEATH_KNOCK_DOWN = 0x27,
    ANIM_GROUP_SWIM_DEATH_KNOCK_OUT = 0x28,
    ANIM_GROUP_SWIM_KNOCK_OUT = 0x29,
    ANIM_GROUP_SWIM_KNOCK_DOWN = 0x2A,
    ANIM_GROUP_SWIM_WALK_FORWARD = 0x2B,   // the first of the movement groups
    ANIM_GROUP_JUMP = 0x43,
    ANIM_GROUP_JUMP_HAND_TO_HAND = 0x52,
    ANIM_GROUP_JUMP_ONE_HAND = 0x61,
    ANIM_GROUP_JUMP_TWO_CLOSE = 0x70,
    ANIM_GROUP_JUMP_TWO_WIDE = 0x7F,       // the last of them
    ANIM_GROUP_SPELL_CAST = 0x80,
    ANIM_GROUP_SWIM_ATTACK_1 = 0x86,
    ANIM_GROUP_SWIM_ATTACK_3 = 0x88
};

// The group each weapon type is held and used with.
enum {
    ANIM_GROUP_HAND_TO_HAND = 0x89,
    ANIM_GROUP_CROSSBOW = 0x8A,
    ANIM_GROUP_BOW_AND_ARROW = 0x8B,
    ANIM_GROUP_THROW_WEAPON = 0x8C,
    ANIM_GROUP_WEAPON_ONE_HAND = 0x8D,
    ANIM_GROUP_WEAPON_TWO_HAND = 0x8E,
    ANIM_GROUP_WEAPON_TWO_WIDE = 0x8F,
    ANIM_GROUP_SHIELD = 0x90,
    ANIM_GROUP_PICK_PROBE = 0x91
};

// What kind of attack each group is, if it is one. Working names, from the
// groups that have them.
enum {
    ATTACK_KIND_NONE_ONCE = 0,     // hits, deaths and knock-downs
    ATTACK_KIND_NONE = 1,          // idles, movement and turning
    ATTACK_KIND_CREATURE = 2,
    ATTACK_KIND_PROJECTILE = 3,
    ATTACK_KIND_SHIELD = 4,
    ATTACK_KIND_PICK_PROBE = 5,
    ATTACK_KIND_SPELL = 6,
    ATTACK_KIND_MELEE = 7
};
extern int g_aiAnimGroupAttackKind[];   // 0x0078b0a8

enum { ANIM_GROUP_COUNT = 150, ANIM_GROUP_NO_GROUP = 0xFF };
extern const char* g_apcAnimationGroupNames[];   // 0x0078a970

#endif // GAME_ANIM_GROUP_H
