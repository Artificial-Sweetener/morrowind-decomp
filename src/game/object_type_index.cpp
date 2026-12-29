// Turning a record tag into its place in the short list of record types.
#include <game/object_type_index.h>

int GetObjectTypeIndex(int iTag) {
    switch (iTag) {
    case 'ITCA': return OBJECT_TYPE_ACTIVATOR;
    case 'APPA': return OBJECT_TYPE_APPARATUS;
    case 'OMRA': return OBJECT_TYPE_ARMOR;
    case 'YDOB': return OBJECT_TYPE_BODY_PART;
    case 'KOOB': return OBJECT_TYPE_BOOK;
    case 'TOLC': return OBJECT_TYPE_CLOTHING;
    case 'TNOC': return OBJECT_TYPE_CONTAINER;
    case 'ROOD': return OBJECT_TYPE_DOOR;
    case 'RGNI': return OBJECT_TYPE_INGREDIENT;
    case 'HGIL': return OBJECT_TYPE_LIGHT;
    case 'KCOL': return OBJECT_TYPE_LOCKPICK;
    case 'CSIM': return OBJECT_TYPE_MISC_ITEM;
    case 'BORP': return OBJECT_TYPE_PROBE;
    case 'APER': return OBJECT_TYPE_REPAIR_TOOL;
    case 'TATS': return OBJECT_TYPE_STATIC;
    case 'PAEW': return OBJECT_TYPE_WEAPON;
    case '_CPN': return OBJECT_TYPE_NPC;
    case 'AERC': return OBJECT_TYPE_CREATURE;
    case 'CVEL': return OBJECT_TYPE_LEVELED_CREATURE;
    case 'LEPS': return OBJECT_TYPE_SPELL;
    case 'HCNE': return OBJECT_TYPE_ENCHANTMENT;
    case 'HCLA': return OBJECT_TYPE_ALCHEMY;
    case 'IVEL': return OBJECT_TYPE_LEVELED_ITEM;
    case 'XETL': return OBJECT_TYPE_NONE;
    }
    return OBJECT_TYPE_NONE;
}
