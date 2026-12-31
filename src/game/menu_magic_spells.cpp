// Rebuild the power and spell columns of the magic menu.
#include <math.h>
#include <stdio.h>
#include <game/magic.h>
#include <game/magic_menu.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui_parts.h>
#include <game/world_controller.h>

extern IteratedList g_kBirthSignColumnD;   // 0x007d4328: spells collected for display
extern UI_ID g_idMenuMagic_power_names;            // 0x007d4318: power names
extern UI_ID g_idMenuMagic_power_costs;            // 0x007d4446: power costs
extern UI_ID g_idMenuMagic_spell_names;
extern UI_ID g_idMenuMagic_spell_costs;
extern UI_ID g_idMenuMagic_spell_percents;
extern UI_ID g_idMenuMagic_Spell;
extern UI_ID g_idMenuMagic_DeleteIndex;    // 0x007d433e: can delete the spell

void UI_SetPartSelectState4(Element*, bool);
bool UI_ShowMagicTooltip(Element*, int, int, int, Element*);
void UI_CollectPlayerSpells();             // 0x005dfd50: working name
float UI_GetSpellChance(Spell* pSpell);    // 0x005e1570: working name

static inline void SetSpellProperties(Element* pRow, Spell* pSpell) {
    pRow->SetProperty((Property)g_idMenuMagic_Spell, (int)pSpell, 8);
    pRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowMagicTooltip, 0x20);
    pRow->SetProperty(UI_PROPERTY_CLICK, (int)UI_MagicMenuSpellClick, 0x20);
}

static inline void SelectReadiedSpell(Element* pMenu, Element* pRow, Spell* pSpell) {
    if (pSpell == g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_pSpell) {
        pMenu->SetProperty((Property)g_idMagicSelectedProperty, (int)pRow, 8);
        UI_SetPartSelectState4(pRow, true);
    }
}

static inline void AllowSpellDeletion(Element* pRow) {
    PropertyValue kValue;
    kValue.m_iInteger = 1;
    pRow->SetProperty((Property)g_idMenuMagic_DeleteIndex, kValue, 1);
}

static inline bool AlwaysSucceeds(const Spell* pSpell) {
    return (pSpell->m_usSpellFlags >> 2) & 1;
}

// 0x005e3d10. The caller's spell argument is unused.
void UI_UpdateSpellsList(Spell*) {
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;

    UI_CollectPlayerSpells();
    char* pcText = g_kThreadSafeStringBuffer.Get();
    Element* pPowerNames = pMenu->Get58(g_idMenuMagic_power_names);
    Element* pPowerCosts = pMenu->Get58(g_idMenuMagic_power_costs);
    Element* pNames = pMenu->Get58(g_idMenuMagic_spell_names);
    Element* pCosts = pMenu->Get58(g_idMenuMagic_spell_costs);
    Element* pPercents = pMenu->Get58(g_idMenuMagic_spell_percents);
    pPowerNames->DestroyChildren();
    pPowerCosts->DestroyChildren();
    pNames->DestroyChildren();
    pCosts->DestroyChildren();
    pPercents->DestroyChildren();
    g_kMagicMenuPowers.RemoveAll();
    g_kMagicMenuSpells.RemoveAll();

    for (IteratedList::Node* pNode = g_kBirthSignColumnD.GetFirst(); pNode; pNode = g_kBirthSignColumnD.GetNext()) {
        Spell* pSpell = (Spell*)pNode->m_pData;
        if (pSpell->m_cCastType == SPELL_CAST_POWER) {
            Element* pName = pPowerNames->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartTextSelect, false);
            g_kMagicMenuPowers.AddTail(pName);
            pName->SetText(pSpell->GetName());
            SetSpellProperties(pName, pSpell);
            SelectReadiedSpell(pMenu, pName, pSpell);

            Element* pCost = pPowerCosts->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartTextSelect, false);
            SetSpellProperties(pCost, pSpell);
            SelectReadiedSpell(pMenu, pCost, pSpell);
        } else if (pSpell->m_cCastType == SPELL_CAST_SPELL) {
            bool bCanDelete = false;
            Element* pName = pNames->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartTextSelect, false);
            g_kMagicMenuSpells.AddTail(pName);
            pName->SetText(pSpell->GetName());
            SetSpellProperties(pName, pSpell);
            if (g_pWorldController->GetMobilePlayer()->GetCombatSpellList()->Contains(pSpell)) {
                bCanDelete = true;
                AllowSpellDeletion(pName);
            }
            SelectReadiedSpell(pMenu, pName, pSpell);

            sprintf(pcText, "%i", pSpell->m_usMagickaCost);
            Element* pCost = pCosts->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartTextSelect, false);
            pCost->SetText(pcText);
            SetSpellProperties(pCost, pSpell);
            if (bCanDelete) AllowSpellDeletion(pCost);
            SelectReadiedSpell(pMenu, pCost, pSpell);

            int iChance = (int)floor(UI_GetSpellChance(pSpell) + 0.5f);
            iChance = iChance > 0 ? iChance : 0;
            if (iChance >= 100) iChance = 100;
            if (AlwaysSucceeds(pSpell)) iChance = 100;
            sprintf(pcText, "/%i", iChance);
            Element* pPercent = pPercents->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartTextSelect, false);
            pPercent->SetText(pcText);
            SetSpellProperties(pPercent, pSpell);
            if (bCanDelete) AllowSpellDeletion(pPercent);
            SelectReadiedSpell(pMenu, pPercent, pSpell);
        }
    }
}
