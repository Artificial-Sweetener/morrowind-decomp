// Steps the cast type of the item being enchanted.
#include <game/object.h>
#include <game/object_type.h>
#include <game/ui.h>
#include <game/weapon.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment;               // 0x007d36bc
extern UI_ID g_idMenuEnchantment_casttype;      // 0x007d35e4
extern UI_ID g_idMenuEnchantment_Value;         // 0x007d3668
extern UI_ID g_idMenuEnchantment_soulcharge;    // 0x007d36c4
extern UI_ID g_idMenuEnchantment_Effect;        // 0x007d36ba
extern UI_ID g_idMenuEnchantment_Item;          // 0x007d358c
extern UI_ID g_idMenuEnchantment_SoulGem;       // 0x007d35a6
extern int g_aiItemCastTypeSettings[];          // 0x007947b8

void __cdecl TES3_UI_UpdateEnchantingMenu();    // 0x005c3840
void UI_EnchantAskForConstant(Element* pElement, int iEvent, int iA, int iB, Element* pSource);   // 0x005c4de0: working name

bool UI_CycleEnchantCastTypeEvent(Element* pElement, int iEvent, int iA, int iB, Element* pSource) {   // 0x005c6050
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (pMenu) {
        Element* pButton = pMenu->FindChild(g_idMenuEnchantment_casttype);
        bool bFull = false;
        PropertyKey kValue = *(PropertyKey*)&g_idMenuEnchantment_Value;
        int iType = pButton->GetProperty(kValue, 1, 0, 0).m_iInteger;
        PropertyKey kCharge = *(PropertyKey*)&g_idMenuEnchantment_soulcharge;
        Element* pCharge = (Element*)pMenu->GetProperty(kCharge, 8, 0, 0).m_pPointer;
        PropertyKey kAmount;
        kAmount.m_id = g_idMenuEnchantment_Effect;
        int iCharge = pCharge->GetProperty(kAmount, 1, 0, 0).m_iInteger;
        if (iCharge >= g_pWorldController->GetGameSettingValue(0x451)) bFull = true;
        if (!bFull && iType == 2) iType = 0;
        else if (iType == 3) iType = 0;
        else iType++;
        Element* pItemElement = pMenu->FindChild(g_idMenuEnchantment_Item);
        if (pItemElement) {
            PropertyKey kItem;
            kItem.m_id = g_idMenuEnchantment_SoulGem;
            BaseObject* pItem = (BaseObject*)pItemElement->GetProperty(kItem, 8, 0, 0).m_pPointer;
            if (pItem) {
                if (pItem->m_kObjectType.Get() != OBJECT_TYPE_BOOK && !iType) iType = 1;
                if (pItem->m_kObjectType.Get() == OBJECT_TYPE_AMMO
                    || (pItem->m_kObjectType.Get() == OBJECT_TYPE_WEAPON && ((Weapon*)pItem)->m_cWeaponType == 0xB)) {
                    iType = 1;
                } else {
                    if (pItem->m_kObjectType.Get() != OBJECT_TYPE_WEAPON && iType == 1) iType = 2;
                }
                if (pItem->m_kObjectType.Get() == OBJECT_TYPE_BOOK) iType = 0;
                pButton->SetText((const char*)g_pWorldController->GetGameSettingValue(g_aiItemCastTypeSettings[iType]));
                pButton->SetProperty((Property)g_idMenuEnchantment_casttype, iType, 1);
                pButton->SetProperty((Property)g_idMenuEnchantment_Value, iType, 1);
                TES3_UI_UpdateEnchantingMenu();
            }
        }
        if (bFull) UI_EnchantAskForConstant(pElement, iEvent, iA, iB, pSource);
    }
    return true;
}
