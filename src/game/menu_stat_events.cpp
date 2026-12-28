// Click handlers of the stat menus that read an integer property of the
// clicked element and pass it on.
#include <game/ui.h>

extern UI_ID g_idMenuStat_message;                  // 0x007d6b82
extern UI_ID g_idMenuRaceSex_Skills;                // 0x007d577e
extern UI_ID g_idMenuStatReview_message;            // 0x007d705e
extern UI_ID g_idMenuStatReview_attribute_strength; // 0x007d7082

void UI_ShowVitalsHelp(int iValue);
void UI_ShowSkillHelp(int iValue);
void BuildSkillTooltip(int iValue);

bool UI_StatMessageClick(int iA, int iB, int iC, int iD, Element* pElement) {
    PropertyKey kKey;
    kKey.m_id = g_idMenuStat_message;
    UI_ShowVitalsHelp(pElement->GetProperty(kKey, 1, 0, 0).m_iInteger);
    return true;
}

bool UI_StatReviewMessageClick(int iA, int iB, int iC, int iD, Element* pElement) {
    PropertyKey kKey;
    kKey.m_id = g_idMenuStatReview_message;
    UI_ShowVitalsHelp(pElement->GetProperty(kKey, 1, 0, 0).m_iInteger);
    return true;
}

bool UI_StatReviewAttributeClick(int iA, int iB, int iC, int iD, Element* pElement) {
    PropertyKey kKey;
    kKey.m_id = g_idMenuStatReview_attribute_strength;
    UI_ShowSkillHelp(pElement->GetProperty(kKey, 1, 0, 0).m_iInteger);
    return true;
}

bool UI_RaceSexSkillsClick(int iA, int iB, int iC, int iD, Element* pElement) {
    if (iA) {
        PropertyKey kKey;
        kKey.m_id = g_idMenuRaceSex_Skills;
        BuildSkillTooltip(pElement->GetProperty(kKey, 1, 0, 0).m_iInteger);
    }
    return true;
}

extern int g_iUnknown7D3E18;        // 0x007d3e18
void UI_ShowJournalQuests(int iA, int iB, int iC, int iD, int iE);

bool UI_ToggleJournalAllQuests(int iA, int iB, int iC, int iD, Element* pElement) {
    if (g_bJournalShowsQuests) {
        g_bJournalShowsAllQuests = !g_bJournalShowsAllQuests;
        g_iUnknown7D3E18 = 0;
        UI_ShowJournalQuests(0, 0, 0, 0, 0);
    }
    return true;
}
