// Which kinds of goods a merchant trades in. Function names are working names.
#include <game/actor.h>
#include <game/misc_item.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/reference.h>

MobileActor* UI_GetServiceActor();   // 0x005bfea0

// The kinds of goods in AIConfig::m_uiMerchantFlags (MWSE's ServiceFlag).
enum MerchantGoods {
    GOODS_WEAPONS = 0x1,
    GOODS_ARMOR = 0x2,
    GOODS_CLOTHING = 0x4,
    GOODS_BOOKS = 0x8,
    GOODS_INGREDIENTS = 0x10,
    GOODS_LOCKPICKS = 0x20,
    GOODS_PROBES = 0x40,
    GOODS_LIGHTS = 0x80,
    GOODS_APPARATUS = 0x100,
    GOODS_REPAIR_TOOLS = 0x200,
    GOODS_MISC = 0x400,
    GOODS_ENCHANTED = 0x1000,
    GOODS_POTIONS = 0x2000
};

static inline int GetObjectType(BaseObject* pObject) { return pObject->m_kObjectType.Get(); }

static inline unsigned int GetMerchantFlags(MobileActor* pMerchant) {
    return ((AIConfig*)pMerchant->m_pReference->m_pBaseObject->GetAIConfig())->m_uiMerchantFlags;
}

// Whether the merchant being talked to trades in this kind of item. A merchant
// of enchanted items takes any of them; keys are never traded.
bool UI_MerchantTradesIn(EquipmentStack* pStack) {   // 0x005a5f00
    bool bTrades = true;
    int iType = GetObjectType(pStack->m_pObject);
    MobileActor* pMerchant = UI_GetServiceActor();
    if (pMerchant) {
        if (pStack->m_pObject->GetEnchantment() && (GetMerchantFlags(pMerchant) & GOODS_ENCHANTED)) return bTrades;
        switch (iType) {
        case OBJECT_TYPE_PROBE:
            if (!(GetMerchantFlags(pMerchant) & GOODS_PROBES)) bTrades = false;
            break;
        case OBJECT_TYPE_APPARATUS:
            if (!(GetMerchantFlags(pMerchant) & GOODS_APPARATUS)) bTrades = false;
            break;
        case OBJECT_TYPE_REPAIR_TOOL:
            if (!(GetMerchantFlags(pMerchant) & GOODS_REPAIR_TOOLS)) bTrades = false;
            break;
        case OBJECT_TYPE_MISC_ITEM:
            if (((Misc*)pStack->m_pObject)->IsKey() || !(GetMerchantFlags(pMerchant) & GOODS_MISC)) bTrades = false;
            break;
        case OBJECT_TYPE_LIGHT:
            if (!(GetMerchantFlags(pMerchant) & GOODS_LIGHTS)) bTrades = false;
            break;
        case OBJECT_TYPE_ALCHEMY:
            if (!(GetMerchantFlags(pMerchant) & GOODS_POTIONS)) bTrades = false;
            break;
        case OBJECT_TYPE_LOCKPICK:
            if (!(GetMerchantFlags(pMerchant) & GOODS_LOCKPICKS)) bTrades = false;
            break;
        case OBJECT_TYPE_ARMOR:
            if (!(GetMerchantFlags(pMerchant) & GOODS_ARMOR)) bTrades = false;
            break;
        case OBJECT_TYPE_BOOK:
            if (!(GetMerchantFlags(pMerchant) & GOODS_BOOKS)) bTrades = false;
            break;
        case OBJECT_TYPE_WEAPON:
        case OBJECT_TYPE_AMMO:
            if (!(GetMerchantFlags(pMerchant) & GOODS_WEAPONS)) bTrades = false;
            break;
        case OBJECT_TYPE_CLOTHING:
            if (!(GetMerchantFlags(pMerchant) & GOODS_CLOTHING)) bTrades = false;
            break;
        case OBJECT_TYPE_INGREDIENT:
            if (!(GetMerchantFlags(pMerchant) & GOODS_INGREDIENTS)) bTrades = false;
            break;
        default:
            bTrades = false;
            break;
        }
    }
    return bTrades;
}
