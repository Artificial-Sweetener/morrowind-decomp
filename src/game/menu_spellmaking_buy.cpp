// Buying the spell made in the spellmaking menu. Function names are working names
// where noted.
#include <stdlib.h>
#include <string.h>
#include <string>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/iterated_list.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuSpellmaking;                   // 0x007d698c
extern UI_ID g_idMenuSpellmaking_Area;              // 0x007d68f2
extern UI_ID g_idMenuSpellmaking_Duration;          // 0x007d68f0
extern UI_ID g_idMenuSpellmaking_Effect;            // 0x007d698e
extern UI_ID g_idMenuSpellmaking_MagHigh;           // 0x007d68d8
extern UI_ID g_idMenuSpellmaking_MagLow;            // 0x007d68f4
extern UI_ID g_idMenuSpellmaking_Scroll;            // 0x007d689c
extern UI_ID g_idMenuSpellmaking_SpellCost;         // 0x007d690e
extern UI_ID g_idMenuSpellmaking_SpellName;         // 0x007d68b8
extern UI_ID g_idMenuSpellmaking_SpellPointCost;    // 0x007d6944
extern UI_ID g_idMenuSpellmaking_Value;             // 0x007d694c
extern int g_aiEffectRangeNameSettings[];           // 0x007947c8
extern char g_szEmptyString[];                      // 0x007c6180

MobileActor* UI_GetServiceActor();                  // 0x005bfea0
std::string UI_GetTextWithoutCursor(Element* pInput);   // 0x0064aac0: working name
void __cdecl UI_RemoveSpellFromList(Spell* pSpell); // 0x005e3d10: working name
bool __cdecl UI_DialogKeyHandler(Element* pElement, int iA, int iB, int iC, Element* pSource);   // 0x00727b50: working name

static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline int GetIntProperty(Element* pElement, PropertyKey kKey) {
    return pElement->GetProperty(kKey, 1, 0, 0).m_iInteger;
}

static inline float GetEffectValue(Element* pElement) {
    PropertyKey kValue;
    kValue.m_id = g_idMenuSpellmaking_Effect;
    return pElement->GetProperty(*(int*)&kValue, 2, 0, 0).m_fFloat;
}

static inline void ShowMessage(int iSetting) {
    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(iSetting), 0, true);
}

static inline bool IsRange(const char* pcRange, int iRange) {
    return _stricmp(pcRange, (const char*)g_pWorldController->GetGameSettingValue(g_aiEffectRangeNameSettings[iRange])) == 0;
}

static inline IteratedList::Node* GetLastNode(IteratedList* pList) {
    IteratedList::Node* pLast = 0;
    IteratedList::Node* pNode = pList->GetFirst();
    while (pNode) {
        pLast = pNode;
        pNode = pNode->m_pNext;
    }
    return pLast;
}

// Checks the name, the effects and the gold, pays the merchant, and gives the
// player a new spell with the effects listed in the menu.
bool UI_BuyMadeSpell() {                            // 0x00622740: working name
    Element* pMenu = UI_FindMenu(g_idMenuSpellmaking);
    if (!pMenu) return true;
    Element* pList = WidgetScrollPane_GetContentPane(GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_Scroll));
    if (!pList) return true;
    int iCount = pList->m_vChildren.size();
    if (iCount < 1) {
        ShowMessage(GMST_sNotifyMessage30);
        return true;
    }
    Element* pName = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellName);
    std::string strName = UI_GetTextWithoutCursor(pName);
    if (!_stricmp(UI_GetTextWithoutCursor(pName).c_str(), g_szEmptyString)) {
        ShowMessage(GMST_sNotifyMessage10);
        return true;
    }
    int iPoints = (int)GetEffectValue(GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellPointCost));
    if (iPoints == 0) {
        ShowMessage(GMST_sEnchantmentMenu8);
        return true;
    }
    PropertyKey kCost;
    kCost.m_id = g_idMenuSpellmaking_SpellCost;
    unsigned int uiCost = (int)GetEffectValue(GetElementProperty(pMenu, kCost));
    if (!uiCost) {
        ShowMessage(GMST_sEnchantmentMenu8);
        return true;
    }
    if ((unsigned int)g_pWorldController->GetMobilePlayer()->GetGoldHeld() >= uiCost) {
        g_pWorldController->GetMobilePlayer()->ModGoldHeld(-(int)uiCost);
        MobileActor* pActor = UI_GetServiceActor();
        if (pActor) {
            int iGold = pActor->m_iBarterGold;
            pActor = UI_GetServiceActor();
            iGold += uiCost;
            pActor->m_iBarterGold = iGold;
        }
        Spell* pSpell = new Spell;
        char* pcName = (char*)malloc(UI_GetTextWithoutCursor(pName).size() + 1);
        strcpy(pcName, UI_GetTextWithoutCursor(pName).c_str());
        pSpell->SetName(pcName);
        delete pcName;
        pSpell->m_usMagickaCost = (int)GetEffectValue(GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuSpellmaking_SpellPointCost));
        pSpell->m_cCastType = 0;
        for (int i = 0; i < iCount; i++) {
            Element* pRow = pList->m_vChildren[i];
            PropertyKey kEffect;
            kEffect.m_id = g_idMenuSpellmaking_Effect;
            MagicEffect* pEffect = (MagicEffect*)pRow->GetProperty(*(int*)&kEffect, 8, 0, 0).m_pPointer;
            const char* pcRange = pRow->GetText();
            PropertyKey kArea;
            kArea.m_id = g_idMenuSpellmaking_Area;
            int iArea = pRow->GetProperty(*(int*)&kArea, 1, 0, 0).m_iInteger;
            int iDuration = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_Duration);
            int iLow = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_MagLow);
            int iHigh = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_MagHigh);
            Effect kNew;
            int iEffect = pEffect->m_iID;
            kNew.m_sEffectID = iEffect;
            if (g_auiEffectFlags[iEffect] & EFFECT_FLAG_TARGET_SKILL) {
                kNew.m_cSkillID = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_Value);
            }
            if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                kNew.m_cAttributeID = GetIntProperty(pRow, *(PropertyKey*)&g_idMenuSpellmaking_Value);
            }
            kNew.m_iRadius = iArea;
            if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_NO_DURATION) kNew.m_iDuration = 1;
            else kNew.m_iDuration = iDuration;
            if (g_auiEffectFlags[pEffect->m_iID] & EFFECT_FLAG_NO_MAGNITUDE) {
                kNew.m_iMagnitudeMin = 1;
                kNew.m_iMagnitudeMax = 1;
            } else {
                kNew.m_iMagnitudeMin = iLow;
                kNew.m_iMagnitudeMax = iHigh;
            }
            if (IsRange(pcRange, 0)) kNew.m_cRangeType = 0;
            else if (IsRange(pcRange, 1)) kNew.m_cRangeType = 1;
            else kNew.m_cRangeType = 2;
            pSpell->m_akEffects[i] = kNew;
        }
        g_pDataHandler->m_pNonDynamicData->AddNewObject(pSpell);
        NPC* pPlayer = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC;
        pPlayer->AddSpell(pSpell);
        if (GetLastNode(g_pWorldController->GetMobilePlayer()->GetCombatSpellList())) UI_RemoveSpellFromList(pSpell);
        Element* pOpen = UI_FindMenu(g_idMenuSpellmaking);
        if (pOpen) {
            g_pWorldController->m_pMenuController->m_pMenuInputController->m_pTextInputFocus = 0;
            UI_SaveMenuPosition(pOpen, 0);
            delete pOpen;
            Element* pDialog = UI_FindMenu(g_idMenuDialog);
            if (pDialog) UI_DialogKeyHandler(pDialog, 0, 0, 0, pDialog);
        }
        AudioController* pAudio = g_pWorldController->m_pAudioController;
        g_pDataHandler->AddSoundById("spellmake success", 0, 0, pAudio->m_ucVolumeMaster * pAudio->m_ucVolumeEffects / 250, 1.0f, 0);
    } else {
        ShowMessage(GMST_sNotifyMessage12);
    }
    return true;
}
