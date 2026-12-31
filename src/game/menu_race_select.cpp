// Choosing a race in the race and sex menu. Function names are working names.
#include <game/mobile.h>
#include <game/npc.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuRaceSex_ListNumber;            // 0x007d57b0
extern UI_ID g_idMenuRaceSex_SelectedText;          // 0x007d57bc
extern UI_ID g_idMenuRaceSex;                       // 0x007d57c8

// A race record as far as it is used here: the object header, then its id.
struct UI_RaceRecord {
    char m_acHeader[0x10];
    char m_szID[32];
};

void __cdecl UI_SetPartSelectState1(Element*, bool);   // 0x0064caa0
void __cdecl UI_SetPartSelectState4(Element*, bool);   // 0x0064cb20
void __cdecl TES3_ui_updateTextSelectColorForState(Element* pElement, int iProperty, int iA, int iB, Element* pSource);   // 0x0064cb60
char* __cdecl UI_ShowRaceDetails(UI_RaceRecord* pRace);       // 0x0060c510: working name
void RefreshSwitches();                                       // 0x0060aeb0
// Event-call signature for UI_RotateRaceSexHead.
bool __cdecl UI_RotateRaceSexHead(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x0060c900

bool __cdecl UI_RaceSexSelectRace(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x0060bb60
    Element* pMenu = UI_FindMenu(g_idMenuRaceSex);
    if (pMenu && pSource) {
        pMenu->TimingUpdate();
        PropertyKey kNumber = *(PropertyKey*)&g_idMenuRaceSex_ListNumber;
        UI_RaceRecord* pRace = (UI_RaceRecord*)pSource->GetProperty(kNumber, 8, 0, 0).m_pPointer;
        PropertyKey kSelected = *(PropertyKey*)&g_idMenuRaceSex_SelectedText;
        Element* pSelected = (Element*)pMenu->GetProperty(kSelected, 8, 0, 0).m_pPointer;
        if (pSelected) {
            UI_SetPartSelectState1(pSelected, 0);
            TES3_ui_updateTextSelectColorForState(pSelected, 0, 0, 0, pSelected);
        }
        UI_SetPartSelectState4(pSource, 0);
        TES3_ui_updateTextSelectColorForState(pSource, 0, 0, 0, pSource);
        pMenu->SetProperty((Property)(unsigned short)g_idMenuRaceSex_SelectedText, (int)pSource, 8);
        UI_ShowRaceDetails(pRace);
        if (pRace && pRace != (UI_RaceRecord*)((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC->GetRace()) {
            NPC* pPlayerNPC = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC;
            const char* pcID = pRace->m_szID;
            pPlayerNPC->SetRaceID(pcID);
            MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
            ((NPC*)pPlayer->m_pFirstPerson)->SetRaceID(pcID);
        }
        RefreshSwitches();
        pMenu->PerformLayout(1);
        UI_ScrollPane_UpdateScrollBars(pMenu);
        UI_RotateRaceSexHead(pElement, iEvent, iData0, iData1, pSource);
    }
    return true;
}
