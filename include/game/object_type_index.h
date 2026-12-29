// The short list of record types the object reports count: an index for each
// record tag, in the order of g_aiObjectTypeTags and g_apcObjectTypeNames.
#ifndef GAME_OBJECT_TYPE_INDEX_H
#define GAME_OBJECT_TYPE_INDEX_H

enum ObjectTypeIndex {
    OBJECT_TYPE_NONE = -1,
    OBJECT_TYPE_ACTIVATOR = 0,
    OBJECT_TYPE_APPARATUS = 1,
    OBJECT_TYPE_ARMOR = 2,
    OBJECT_TYPE_BODY_PART = 3,
    OBJECT_TYPE_BOOK = 4,
    OBJECT_TYPE_CLOTHING = 5,
    OBJECT_TYPE_CONTAINER = 6,
    OBJECT_TYPE_DOOR = 7,
    OBJECT_TYPE_INGREDIENT = 8,
    OBJECT_TYPE_LIGHT = 9,
    OBJECT_TYPE_LOCKPICK = 10,
    OBJECT_TYPE_MISC_ITEM = 11,
    OBJECT_TYPE_PROBE = 12,
    OBJECT_TYPE_REPAIR_TOOL = 13,
    OBJECT_TYPE_STATIC = 14,
    OBJECT_TYPE_WEAPON = 15,
    OBJECT_TYPE_NPC = 16,
    OBJECT_TYPE_CREATURE = 17,
    OBJECT_TYPE_LEVELED_CREATURE = 18,
    OBJECT_TYPE_SPELL = 19,
    OBJECT_TYPE_ENCHANTMENT = 20,
    OBJECT_TYPE_ALCHEMY = 21,
    OBJECT_TYPE_LEVELED_ITEM = 22,
    OBJECT_TYPE_COUNT = 24
};

// The index of a record tag, or OBJECT_TYPE_NONE. Working name.
int GetObjectTypeIndex(int iTag);   // 0x0047b480

#endif // GAME_OBJECT_TYPE_INDEX_H
