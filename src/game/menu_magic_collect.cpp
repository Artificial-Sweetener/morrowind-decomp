// Collect the player's spells and powers for the magic menu.
#include <game/birthsign.h>
#include <game/mobile.h>
#include <game/race.h>
#include <game/world_controller.h>

extern IteratedList g_kBirthSignColumnD;   // 0x007d4328: spells collected for display
void SortColumnByName(IteratedList* pList);
void UI_CollectSpells(IteratedList* pList);

static inline void AppendSpells(IteratedList& rkSpells, IteratedList* pSource) {
    if (pSource) {
        for (IteratedList::Node* pNode = pSource->GetFirst(); pNode; pNode = pSource->GetNext())
            rkSpells.AddTail(pNode->GetData());
    }
}

void UI_CollectPlayerSpells() {   // 0x005dfd50
    g_kBirthSignColumnD.RemoveAll();
    IteratedList kSpells;
    AppendSpells(kSpells, g_pWorldController->GetMobilePlayer()->GetCombatSpellList());
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    AppendSpells(kSpells, pPlayer->m_pNPCInstance->GetRace()->GetAbilitiesList());
    if (g_pWorldController->GetMobilePlayer()->m_pBirthsign) {
        Birthsign* pSign = (Birthsign*)g_pWorldController->GetMobilePlayer()->m_pBirthsign;
        AppendSpells(kSpells, &pSign->m_kSpells.m_kList);
    }
    SortColumnByName(&kSpells);
    UI_CollectSpells(&kSpells);
    kSpells.RemoveAll();
}
