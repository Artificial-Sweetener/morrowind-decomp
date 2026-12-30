// Select a spell from the magic menu, or request deletion with the modifier held.
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/magic_menu.h>
#include <game/mobile.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_Spell;

// The delete handler uses only the first of the five event arguments.
bool UI_DeleteSpellClick(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget);
void UI_HighlightMagicEntry(Element* pSelected, int iProperty, UI_ID id);
void UI_MagicMenu_UpdateEnchantedItemSelection();

static inline bool IsAlwaysSucceeds(const Spell* pSpell) {
    return (pSpell->m_usSpellFlags >> 2) & 1;
}

bool __cdecl UI_MagicMenuSpellClick(Element* pSource, int iEvent, int iData0, int iData1, Element* pWidget) {   // 0x005e1910
    if (g_pWorldController->m_pMenuController->m_pMenuInputController->m_iModifierKeys & MODIFIER_SHIFT) {
        return UI_DeleteSpellClick(pSource, iEvent, iData0, iData1, pWidget);
    }
    if (pSource) {
        Element* pMenu = UI_FindMenu(g_idMenuMagic);
        if (pMenu) {
            PropertyKey kSpell = *(PropertyKey*)&g_idMenuMagic_Spell;
            Spell* pSpell = (Spell*)pSource->GetProperty(kSpell, 8, 0, 0).m_pPointer;
            if (pSpell) {
                const char* pcName = pSpell->GetName();
                pMenu->SetText(pcName);
                if (UI_FindMenu(g_idMenuMulti)) {
                    NonDynamicData* pData = g_pDataHandler->GetNonDynamicData();
                    MagicEffect* pEffect = pData->GetMagicEffect(pSpell->m_akEffects[0].m_sEffectID);
                    UI_SetHudMagicText(pEffect->m_szIcon, pcName, (int)pSpell);
                    if (IsAlwaysSucceeds(pSpell)) {
                        UI_UpdateCurrentMagicFillBar(100, 100, 0.5f, 1.0f, 0.5f);
                    } else {
                        int iChance = FloatToInt(
                            pSpell->CalculateCastChance(g_pWorldController->GetMobilePlayer(), false, 0));
                        UI_UpdateCurrentMagicFillBar(iChance, 100, 0.5f, 1.0f, 0.5f);
                    }
                }

                UI_HighlightMagicEntry(pSource, UI_PROPERTY_NULL, g_idMenuMagic_Spell);
                pMenu->SetProperty((unsigned short)g_idMagicSelectedProperty, (int)pSource, 8);
                g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromSourceCombo(pSpell, 1);
                g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromEquipmentStack(0);
                UI_MagicMenu_UpdateEnchantedItemSelection();
                pMenu->PerformLayout(1);
            }
        }
    }
    return true;
}
