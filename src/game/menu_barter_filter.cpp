// Whether the barter menu's filter buttons let an item's tile show. Function
// names are working names.
#include <game/inventory_data.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/ui.h>

extern UI_ID g_idMenuBarter_MagicFilter;            // 0x007d26ac
extern UI_ID g_idMenuBarter_WeaponFilter;           // 0x007d26c0
extern UI_ID g_idMenuBarter_FilterOnOff;            // 0x007d274c
extern UI_ID g_idMenuBarter_Wornfilter;             // 0x007d2780
extern UI_ID g_idMenuBarter_MiscFilter;             // 0x007d2850
extern UI_ID g_idMenuBarter_ApparelFilter;          // 0x007d2852

// The key is the last argument so that it is read before the button is
// looked up, as in the original.
static inline int IsOn(Element* pButton, PropertyKey kKey) {
    return pButton->GetProperty(kKey, 1, 0, 0).m_iInteger;
}

// The same rules as TES3_FilterInventoryTile: with the worn filter on everything
// shows. Otherwise the item's category button must be on; an enchanted item also
// shows under the magic button. The menu is used before it is tested (as in the
// original).
bool UI_BarterFilterShowsItem(InventoryTile* pTile, BaseObject* pItem) {   // 0x005a5430
    bool bShow = true;
    Element* pMenu = UI_FindMenu(g_idMenuBarter);
    Element* pWorn = pMenu->Get58(g_idMenuBarter_Wornfilter);
    if (pWorn && IsOn(pWorn, *(PropertyKey*)&g_idMenuBarter_FilterOnOff)) return bShow;
    if (pMenu) {
        switch (pItem->m_kObjectType.Get()) {
        case OBJECT_TYPE_ALCHEMY:
        case OBJECT_TYPE_ENCHANTMENT:
            if (!IsOn(pMenu->Get58(g_idMenuBarter_MagicFilter), *(PropertyKey*)&g_idMenuBarter_FilterOnOff))
                bShow = false;
            break;
        case OBJECT_TYPE_WEAPON:
        case OBJECT_TYPE_AMMO:
            if (!IsOn(pMenu->Get58(g_idMenuBarter_WeaponFilter), *(PropertyKey*)&g_idMenuBarter_FilterOnOff))
                bShow = false;
            break;
        case OBJECT_TYPE_ARMOR:
        case OBJECT_TYPE_CLOTHING:
            if (!IsOn(pMenu->Get58(g_idMenuBarter_ApparelFilter), *(PropertyKey*)&g_idMenuBarter_FilterOnOff))
                bShow = false;
            break;
        case OBJECT_TYPE_LOCKPICK:
        case OBJECT_TYPE_MISC_ITEM:
        case OBJECT_TYPE_REPAIR_TOOL:
        case OBJECT_TYPE_APPARATUS:
        case OBJECT_TYPE_PROBE:
        case OBJECT_TYPE_LIGHT:
        case OBJECT_TYPE_BOOK:
        case OBJECT_TYPE_INGREDIENT:
            if (!IsOn(pMenu->Get58(g_idMenuBarter_MiscFilter), *(PropertyKey*)&g_idMenuBarter_FilterOnOff))
                bShow = false;
            break;
        }
        if (pItem->GetEnchantment()
            && IsOn(pMenu->Get58(g_idMenuBarter_MagicFilter), *(PropertyKey*)&g_idMenuBarter_FilterOnOff))
            bShow = true;
    }
    return bShow;
}
