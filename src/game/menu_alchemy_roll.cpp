// The alchemy menu's skill roll.
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/skill.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuAlchemy_mortar_slot;           // 0x007d221c
extern UI_ID g_idMenuAlchemy_object;                // 0x007d2344: working name

// Rolls the player's Alchemy, with a tenth of Intelligence and of Luck, against
// 100. Returns the strength of the potion, from the total and the mortar's
// quality, or -1 if the roll fails.
float TES3_alchemySkillRoll() {   // 0x0059d610
    Element* pMenu = UI_FindMenu(g_idMenuAlchemy);
    float fStrength = -1.0f;
    if (pMenu) {
        float fSkill = g_pWorldController->GetMobilePlayer()->GetSkillValue(SKILL_ALCHEMY);
        float fLuck = (g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent()) * 0.1f;
        float fTotal = g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_INTELLIGENCE].GetCurrent() * 0.1f + fSkill + fLuck;
        if (TES3_Rand(0) % 100 > fTotal) return -1.0f;
        Element* pSlot = pMenu->Get58(g_idMenuAlchemy_mortar_slot);
        float fQuality = 0.0f;
        PropertyKey kKey = *(PropertyKey*)&g_idMenuAlchemy_object;
        Object* pMortar = (Object*)pSlot->GetProperty(kKey, 8, 0, 0).m_pPointer;
        if (pMortar) fQuality = pMortar->GetQuality();
        fStrength = g_pWorldController->GetFloatGameSetting(GMST_fPotionStrengthMult) * fQuality * fTotal;
    }
    return fStrength;
}
