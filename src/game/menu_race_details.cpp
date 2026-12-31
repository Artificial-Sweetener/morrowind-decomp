// The race's powers and skill bonuses in the race and sex menu.
#include <stdio.h>
#include <game/iterated_list.h>
#include <game/magic.h>
#include <game/race.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuRaceSex;                       // 0x007d57c8
extern UI_ID g_idMenuRaceSex_text;                  // 0x007d590c
extern UI_ID g_idMenuRaceSex_ListNumber;            // 0x007d57b0
extern UI_ID g_idMenuRaceSex_Skills;                // 0x007d577e

struct UI_RaceRecord;

bool UI_RaceSexSkillsClick(int iA, int iB, int iC, int iD, Element* pElement);   // a skill's help
bool UI_RaceSexPowerHelp(int iA, int iB, int iC, int iD, Element* pElement);     // 0x0060bd90: working name

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

// NOT MATCHING YET (0x0060c510): 533 bytes, 4 differ: after the powers loop
// the original reloads the menu (esi) before the race (edi), ours the race first.
char* __cdecl UI_ShowRaceDetails(UI_RaceRecord* pRecord) {   // 0x0060c510
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    Race* pRace = (Race*)pRecord;
    if (pRace) {
        Element* pMenu = UI_FindMenu((unsigned short)g_idMenuRaceSex);
        Element* pList = pMenu->FindChild((unsigned short)g_idMenuRaceSex_text);
        pList->DestroyChildren();
        Element* pTitle = pList->CreateLabel((UI_ID)UI_PROPERTY_NULL, (const char*)g_pWorldController->GetGameSettingValue(0x2E6), false, false);
        pTitle->SetPaletteColour((UI_ID)UI_PROPERTY_HEADER_COLOR);
        IteratedList* pSpells = pRace->GetAbilitiesList();
        for (IteratedList::Node* p = pSpells->GetFirst(); p; p = pSpells->GetNext()) {
            Spell* pSpell = (Spell*)p->m_pData;
            Element* pLabel = pList->CreateLabel((UI_ID)UI_PROPERTY_NULL, pSpell->GetName(), false, false);
            PropertyValue kSpell;
            kSpell.m_pPointer = pSpell;
            pLabel->SetProperty((Property)(unsigned short)g_idMenuRaceSex_ListNumber, kSpell, 8);
            pLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_RaceSexPowerHelp, 0x20);
        }

        pList = pMenu->FindChild((unsigned short)g_idMenuRaceSex_Skills);
        pList->DestroyChildren();
        Element* pHeading = pList->CreateLabel((UI_ID)UI_PROPERTY_NULL, (const char*)g_pWorldController->GetGameSettingValue(0x2F3), false, false);
        pHeading->SetPaletteColour((UI_ID)UI_PROPERTY_HEADER_COLOR);
        for (int i = 0; i < 7; i++) {
            if (pRace->m_akSkillBonuses[i].m_iSkill != -1) {
                Element* pRow = pList->CreateBlock((UI_ID)UI_PROPERTY_NULL, false);
                pRow->m_fWidthProportional = 1.0f;
                pRow->SetAutoHeight(true);
                pRow->SetProperty((Property)0xFFFF8054, ValueOf(-1.0f), 2);
                pRow->SetProperty(UI_PROPERTY_HELP, (int)UI_RaceSexSkillsClick, 0x20);
                pRow->SetProperty((Property)(unsigned short)g_idMenuRaceSex_Skills, ValueOf(pRace->m_akSkillBonuses[i].m_iSkill), 1);
                pRow->CreateLabel((UI_ID)UI_PROPERTY_NULL,
                                  (const char*)g_pWorldController->GetGameSettingValue(0x380 + pRace->m_akSkillBonuses[i].m_iSkill),
                                  false, false);
                sprintf(pcBuffer, "%d ", pRace->m_akSkillBonuses[i].m_uiBonus);
                pRow->CreateLabel((UI_ID)UI_PROPERTY_NULL, pcBuffer, false, false);
            }
        }
    }
    return pcBuffer;
}
