// Journal menu: show the topics or quests bookmark in the pressed, over or idle state.
#include <game/ui.h>

extern UI_ID g_idMenuJournal;                   // 0x007d3dc0
extern UI_ID g_idMenuJournal_button_bookmark_topics_idle;      // 0x007d3cee
extern UI_ID g_idMenuJournal_button_bookmark_topics_over;      // 0x007d3cb4
extern UI_ID g_idMenuJournal_button_bookmark_topics_pressed;   // 0x007d3dfa
extern UI_ID g_idMenuJournal_button_bookmark_quests_idle;      // 0x007d3d50
extern UI_ID g_idMenuJournal_button_bookmark_quests_over;      // 0x007d3d98
extern UI_ID g_idMenuJournal_button_bookmark_quests_pressed;   // 0x007d3d14

bool UI_JournalTopicsBookmarkState(int iUnused, short sEvent) {
    if (!g_bJournalShowsQuests) return true;
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    Element* pIdle = pMenu->FindChild(g_idMenuJournal_button_bookmark_topics_idle);
    if (sEvent == UI_PROPERTY_IDLE) pIdle->SetFlag57F2(1); else pIdle->SetFlag57F2(0);
    Element* pOver = pMenu->FindChild(g_idMenuJournal_button_bookmark_topics_over);
    if (sEvent == UI_PROPERTY_OVER) pOver->SetFlag57F2(1); else pOver->SetFlag57F2(0);
    Element* pPressed = pMenu->FindChild(g_idMenuJournal_button_bookmark_topics_pressed);
    if (sEvent == UI_PROPERTY_PRESSED) pPressed->SetFlag57F2(1); else pPressed->SetFlag57F2(0);
    if (!bHadRequest && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
    return true;
}

bool UI_JournalQuestsBookmarkState(int iUnused, short sEvent) {
    if (g_bJournalShowsQuests) return true;
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    Element* pIdle = pMenu->FindChild(g_idMenuJournal_button_bookmark_quests_idle);
    if (sEvent == UI_PROPERTY_IDLE) pIdle->SetFlag57F2(1); else pIdle->SetFlag57F2(0);
    Element* pOver = pMenu->FindChild(g_idMenuJournal_button_bookmark_quests_over);
    if (sEvent == UI_PROPERTY_OVER) pOver->SetFlag57F2(1); else pOver->SetFlag57F2(0);
    Element* pPressed = pMenu->FindChild(g_idMenuJournal_button_bookmark_quests_pressed);
    if (sEvent == UI_PROPERTY_PRESSED) pPressed->SetFlag57F2(1); else pPressed->SetFlag57F2(0);
    if (!bHadRequest && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
    return true;
}
