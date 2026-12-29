// What an item is worth in a trade, and whether the merchant takes an offer.
#include <stdlib.h>
#include <game/actor.h>
#include <game/alchemy.h>
#include <game/creature.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/light.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/skill.h>
#include <game/util.h>
#include <game/world_controller.h>

extern int g_iUnknown7D2878;         // 0x007d2878: what the goods are worth, below 0 when the player pays
extern int g_iBarterPrice;           // 0x007d287c: what the player offers, with the same sign
MobileActor* UI_GetServiceActor();   // 0x005bfea0

// The merchant's side of a trade; a method of MobileActor. Declared here because
// another declaration in mobile.h changes the code of SpellEffectOpen.
class UI_Merchant {
public:
    // Whether the merchant takes an offer that is iPercent short of the price:
    // the roll must not exceed a limit set by both sides' skills. Working name.
    bool AcceptsBarterOffer(int iRoll, int iPercent, bool bBuying);   // 0x0052ad30
};

// Whether the merchant takes the offer. An accepted haggle exercises Mercantile.
bool BarterOffer() {   // 0x005a66c0
    int iRoll = TES3_Rand(0) % 100;
    Skill* pSkill = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_MERCANTILE);
    int iPercent;
    bool bAccepted;
    if (g_iUnknown7D2878 < 0) {
        if (g_iBarterPrice > 0) return false;
        if (abs(g_iUnknown7D2878) > abs(g_iBarterPrice)) {
            iPercent = (float)(abs(g_iUnknown7D2878) - abs(g_iBarterPrice)) / abs(g_iUnknown7D2878) * 100.0f;
            bAccepted = ((UI_Merchant*)UI_GetServiceActor())->AcceptsBarterOffer(iRoll, iPercent, true);
            if (bAccepted) {
                float fProgress = pSkill->m_afProgressActions[0];
                g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_MERCANTILE, iPercent * fProgress);
            }
            return bAccepted;
        }
    }
    if (g_iUnknown7D2878 < g_iBarterPrice) {
        iPercent = (float)(abs(g_iBarterPrice) - abs(g_iUnknown7D2878)) / abs(g_iBarterPrice) * 100.0f;
        bAccepted = ((UI_Merchant*)UI_GetServiceActor())->AcceptsBarterOffer(iRoll, iPercent, false);
        if (bAccepted) {
            float fProgress = pSkill->m_afProgressActions[0];
            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_MERCANTILE, iPercent * fProgress);
        }
        return bAccepted;
    } else {
        return true;
    }
}

// The value of one item, scaled by its condition, uses or time left. A filled
// soul gem is worth its base value times the points of the soul. The function
// must not be the first in the file: VC6 would give each case its own ending.
int CalculateBarterItemValue(EquipmentStack* pStack) {   // 0x005a46e0
    Object* pItem = (Object*)pStack->m_pObject;
    ItemData* pItemData = pStack->m_pItemData;
    int iValue = pItem->GetValue();
    switch (pItem->m_kObjectType.Get()) {
    case OBJECT_TYPE_MISC_ITEM:
        if (IsSoulGem(pItem) && pItemData && pItemData->m_iSoul && pItemData->m_fCharge != -1.0f)
            iValue *= ((Creature*)pItemData->m_iSoul)->m_kData.m_iSoul;
        break;
    case OBJECT_TYPE_ALCHEMY:
        iValue = ((Alchemy*)pStack->m_pObject)->m_usValue;
        break;
    case OBJECT_TYPE_LIGHT:
        if (pItemData) iValue = pItemData->m_fTimeLeft / ((Light*)pItem)->m_iTime * iValue;
        break;
    case OBJECT_TYPE_WEAPON:
    case OBJECT_TYPE_ARMOR:
        if (pItemData) iValue = (float)pItemData->m_iCondition / pItem->GetDurability() * iValue;
        break;
    case OBJECT_TYPE_LOCKPICK:
    case OBJECT_TYPE_PROBE:
    case OBJECT_TYPE_REPAIR_TOOL:
        if (pItemData) iValue = (float)pItemData->m_iCondition / pItem->GetUses() * iValue;
        break;
    }
    return iValue;
}
