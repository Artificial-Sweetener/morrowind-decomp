// Takes a spell out of the three columns of the magic menu's spell list.
#include <game/magic_menu.h>
#include <game/ui.h>

class Spell;

extern UI_ID g_idMenuMagic;                   // 0x007d431e
extern UI_ID g_idMenuMagic_spell_names;       // 0x007d43f4
extern UI_ID g_idMenuMagic_spell_costs;       // 0x007d43d0
extern UI_ID g_idMenuMagic_spell_percents;    // 0x007d4354
extern UI_ID g_idMenuMagic_Spell;             // 0x007d431c

bool UI_RemoveSpellFromGUIList(Spell* pSpell) {   // 0x005e3bd0
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    pMenu->TimingUpdate();
    Element* pNames = pMenu->FindChild(g_idMenuMagic_spell_names);
    Element* pCosts = pMenu->FindChild(g_idMenuMagic_spell_costs);
    Element* pPercents = pMenu->FindChild(g_idMenuMagic_spell_percents);
    std::vector<Element*>::reverse_iterator itName = pNames->m_vChildren.rbegin();
    std::vector<Element*>::reverse_iterator itCost = pCosts->m_vChildren.rbegin();
    std::vector<Element*>::reverse_iterator itPercent = pPercents->m_vChildren.rbegin();
    std::vector<Element*>::reverse_iterator itEnd = pNames->m_vChildren.rend();
    for (; itName != itEnd; ++itName, ++itCost, ++itPercent) {
        Element* pName = *itName;
        Element* pCost = *itCost;
        Element* pPercent = *itPercent;
        PropertyKey kKey = *(PropertyKey*)&g_idMenuMagic_Spell;
        if (pName->GetProperty(kKey, 8, 0, 0).m_pPointer == pSpell) {
            g_kMagicMenuSpells.RemoveData(pName);
            if (pName) delete pName;
            if (pCost) delete pCost;
            if (pPercent) delete pPercent;
            break;
        }
    }
    pMenu->PerformLayout(true);
    return true;
}
