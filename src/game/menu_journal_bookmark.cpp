// What the journal's bookmark lists: the topics' letters, the topics of a
// letter, or the quests.
#include <stdio.h>
#include <string.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/dialogue.h>
#include <game/iterated_list.h>
#include <game/menu_dialog.h>
#include <game/mobile.h>
#include <game/quest.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuJournal;                       // 0x007d3dc0
extern UI_ID g_idMenuJournal_bookmark_layout;       // 0x007d3cf4
extern UI_ID g_idMenuJournal_focus;                 // 0x007d3ce0
extern UI_ID g_idMenuJournal_last_index;            // 0x007d3e0a
extern UI_ID g_idMenuJournal_selecttopics;          // 0x007d3dc8
extern UI_ID g_idMenuJournal_text;                  // 0x007d3cbc
extern UI_ID g_idMenuJournal_topics_index_1;        // 0x007d3cdc
extern UI_ID g_idMenuJournal_topics_index_2;        // 0x007d3d64
extern UI_ID g_idMenuJournal_topicscroll;           // 0x007d3ddc
extern UI_ID g_idPartTextSelect_idle_color;         // 0x007d8384
extern UI_ID g_idPartTextSelect_over_color;         // 0x007d834c
extern UI_ID g_idPartTextSelect_pressed_color;      // 0x007d8476
extern int g_iUnknown7D3E18;                        // 0x007d3e18

extern "C" void UI_CreatePartHorizontalScrollPane();   // 0x00648fd0
bool UI_JournalLinkClick(Element*, int, int, int, Element*);   // 0x005d70c0
bool UI_JournalTopicClick(int, int, int, int, Element*);       // 0x005d7fd0
void UI_JournalShowBookmarkButtons();               // 0x005d8130
void UI_ScrollSetCurrent(Element* pElement, int iValue);   // 0x00649da0

static inline PropertyValue PropertyOf(int iProperty) {
    PropertyValue kValue;
    kValue.m_iInteger = iProperty;
    return kValue;
}

static inline void SetColours(Element* pElement, int iIdle, int iOver, int iPressed) {
    pElement->SetPaletteColour(iIdle);
    pElement->SetProperty((Property)(unsigned short)g_idPartTextSelect_idle_color, PropertyOf(iIdle), UI_PROPERTY_TYPE_PROPERTY);
    pElement->SetProperty((Property)(unsigned short)g_idPartTextSelect_over_color, PropertyOf(iOver), UI_PROPERTY_TYPE_PROPERTY);
    pElement->SetProperty((Property)(unsigned short)g_idPartTextSelect_pressed_color, PropertyOf(iPressed), UI_PROPERTY_TYPE_PROPERTY);
}

// An empty, hidden list in place of what the bookmark shows.
static inline void CreateJournalList() {
    Element* pJournal = UI_FindMenu(g_idMenuJournal);
    Element* pLayout = pJournal->Get58(g_idMenuJournal_bookmark_layout);
    pLayout->DestroyChildren();
    Element* pBlock = pLayout->CreateBlock(g_idMenuJournal_selecttopics, false);
    pBlock->m_fWidthProportional = 1.0f;
    pBlock->m_fHeightProportional = 1.0f;
    pBlock->SetVisible(false);
    Element* pScroll = pBlock->CreateWidget(g_idMenuJournal_topicscroll, (int)UI_CreatePartHorizontalScrollPane, 0);
    pScroll->SetIcon(g_acEmptyText);
    Element* pContent = WidgetScrollPane_GetContentPane(pScroll);
    pContent->SetWidth(200);
}

// Lists the player's topics that begin with the clicked letter.
bool UI_JournalLetterClick(int iA, int iB, int iC, int iD, Element* pSource) {
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    pMenu->TimingUpdate();
    PropertyKey kText = *(PropertyKey*)&g_idMenuJournal_text;
    int iLetter = pSource->GetProperty(kText, 1, 0, 0).m_iInteger;
    pMenu->SetProperty((Property)(unsigned short)g_idMenuJournal_last_index, iLetter, 1);
    CreateJournalList();
    char* pcLetter = g_kThreadSafeStringBuffer.Get();
    char* pcNext = g_kThreadSafeStringBuffer.GetSecondary();
    sprintf(pcLetter, "%c", (char)iLetter);
    sprintf(pcNext, "%c", (char)iLetter + 1);
    Element* pBlock = pMenu->Get58(g_idMenuJournal_selecttopics);
    pBlock->SetVisible(true);
    Element* pScroll = pMenu->Get58(g_idMenuJournal_topicscroll);
    IteratedList* pTopics = g_pWorldController->GetMobilePlayer()->m_pDialogueList;
    Element* pPane = pScroll->Get58(g_idPartScrollPane_pane);
    if (pPane) {
        pPane->DestroyChildren();
        pPane->SetProperty(UI_PROPERTY_WRAP_TEXT, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
        for (IteratedList::Node* pNode = pTopics->GetFirst(); pNode; pNode = pTopics->GetNext()) {
            Dialogue* pTopic = (Dialogue*)pNode->m_pData;
            unsigned char aucFirst[2];   // the first letter without its accent
            aucFirst[0] = *pTopic->GetTopicName();
            aucFirst[1] = 0;
            if (aucFirst[0] >= 0x80) aucFirst[0] = g_aucTopicSortChars[aucFirst[0]];
            if (!_strnicmp(pcLetter, (char*)aucFirst, 1)) {
                Element* pEntry = pPane->CreateWidget(UI_PROPERTY_NULL, (int)UI_CreatePartTextSelect, 0);
                pEntry->SetText(pTopic->GetTopicName());
                pEntry->SetProperty((Property)(unsigned short)g_idPartHyperText_dialog, (int)pTopic, 8);
                pEntry->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalLinkClick, 0x20);
                SetColours(pEntry, UI_PROPERTY_JOURNAL_TOPIC_COLOR, UI_PROPERTY_JOURNAL_TOPIC_OVER_COLOR, UI_PROPERTY_JOURNAL_TOPIC_PRESSED_COLOR);
                pEntry->SetProperty(UI_PROPERTY_FOCUSABLE, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
            }
        }
    }
    pMenu->PerformLayout(1);
    g_pDataHandler->AddSoundById("Book page", 0, 0,
        g_pWorldController->m_pAudioController->m_ucVolumeMaster * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250,
        1.0f, 0);
    return true;
}

// Two columns of letters.
bool UI_ShowJournalTopicLetters() {
    Element* pJournal = UI_FindMenu(g_idMenuJournal);
    Element* pLayout = pJournal->Get58(g_idMenuJournal_bookmark_layout);
    pLayout->DestroyChildren();
    Element* pColumn;
    int iLetter;
    pColumn = pLayout->CreateBlock(UI_PROPERTY_NULL, false);
    pColumn->m_fWidthProportional = 1.0f;
    pColumn->SetAutoHeight(true);
    pColumn->m_iBorderAllSides = 8;
    pColumn->m_iBorderLeft = 0x18;
    pColumn->SetProperty(UI_PROPERTY_FLOW, PropertyOf(UI_PROPERTY_TOP_TO_BOTTOM), UI_PROPERTY_TYPE_PROPERTY);
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    for (iLetter = 'A'; iLetter < 'N'; iLetter++) {
        Element* pLetter = pColumn->CreateWidget(g_idMenuJournal_topics_index_1, (int)UI_CreatePartTextSelect, 0);
        if (iLetter == 'A') pLetter->SetMenuID(g_idMenuJournal_focus);
        SetColours(pLetter, UI_PROPERTY_JOURNAL_TOPIC_COLOR, UI_PROPERTY_JOURNAL_TOPIC_OVER_COLOR, UI_PROPERTY_JOURNAL_TOPIC_PRESSED_COLOR);
        pLetter->SetProperty(UI_PROPERTY_FOCUSABLE, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
        pLetter->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalLetterClick, 0x20);
        pLetter->SetProperty((Property)(unsigned short)g_idMenuJournal_text, iLetter, 1);
        sprintf(pcBuffer, "( %c )", (char)iLetter);
        pLetter->SetText(pcBuffer);
    }
    pColumn = pLayout->CreateBlock(UI_PROPERTY_NULL, false);
    pColumn->m_fWidthProportional = 1.0f;
    pColumn->SetAutoHeight(true);
    pColumn->m_iBorderAllSides = 8;
    pColumn->m_iBorderRight = 0x18;
    pColumn->SetProperty(UI_PROPERTY_FLOW, PropertyOf(UI_PROPERTY_TOP_TO_BOTTOM), UI_PROPERTY_TYPE_PROPERTY);
    PropertyValue kCentre;
    kCentre.m_fFloat = 0.5f;
    pColumn->SetProperty(UI_PROPERTY_ALIGN_X, kCentre, 2);
    for (iLetter = 'N'; iLetter < 'Z' + 1; iLetter++) {
        Element* pLetter = pColumn->CreateWidget(g_idMenuJournal_topics_index_2, (int)UI_CreatePartTextSelect, 0);
        SetColours(pLetter, UI_PROPERTY_JOURNAL_TOPIC_COLOR, UI_PROPERTY_JOURNAL_TOPIC_OVER_COLOR, UI_PROPERTY_JOURNAL_TOPIC_PRESSED_COLOR);
        pLetter->SetProperty(UI_PROPERTY_FOCUSABLE, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
        pLetter->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalLetterClick, 0x20);
        pLetter->SetProperty((Property)(unsigned short)g_idMenuJournal_text, iLetter, 1);
        sprintf(pcBuffer, "( %c )", (char)iLetter);
        pLetter->SetText(pcBuffer);
    }
    return true;
}

// Lists the started quests; the finished ones only when all are wanted.
bool UI_ShowJournalQuests(int iA, int iB, int iC, int iD, int iE) {
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    pMenu->Get58(g_idMenuJournal_bookmark_layout)->DestroyChildren();
    CreateJournalList();
    Element* pBlock = pMenu->Get58(g_idMenuJournal_selecttopics);
    pBlock->SetVisible(true);
    Element* pScroll = pMenu->Get58(g_idMenuJournal_topicscroll);
    QuestList* pQuests = g_pWorldController->m_pJournalController;
    Element* pPane = pScroll->Get58(g_idPartScrollPane_pane);
    if (pPane) {
        pPane->DestroyChildren();
        pPane->SetProperty(UI_PROPERTY_WRAP_TEXT, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
        for (IteratedList::Node* pNode = pQuests->m_kQuests.GetFirst(); pNode; pNode = pQuests->m_kQuests.GetNext()) {
            Quest* pQuest = (Quest*)pNode->m_pData;
            if (pQuest->IsStarted() && (!pQuest->IsFinished() || g_bJournalShowsAllQuests)) {
                Element* pEntry = pPane->CreateWidget(UI_PROPERTY_NULL, (int)UI_CreatePartTextSelect, 0);
                pEntry->SetText(pQuest->m_pcName);
                pEntry->SetProperty((Property)(unsigned short)g_idPartHyperText_dialog, (int)pQuest, 8);
                pEntry->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalTopicClick, 0x20);
                if (pQuest->IsFinished()) {
                    SetColours(pEntry, UI_PROPERTY_JOURNAL_FINISHED_QUEST_COLOR, UI_PROPERTY_JOURNAL_FINISHED_QUEST_OVER_COLOR, UI_PROPERTY_JOURNAL_FINISHED_QUEST_PRESSED_COLOR);
                } else {
                    SetColours(pEntry, UI_PROPERTY_JOURNAL_TOPIC_COLOR, UI_PROPERTY_JOURNAL_TOPIC_OVER_COLOR, UI_PROPERTY_JOURNAL_TOPIC_PRESSED_COLOR);
                }
                pEntry->SetProperty(UI_PROPERTY_FOCUSABLE, PropertyOf(UI_PROPERTY_TRUE), UI_PROPERTY_TYPE_PROPERTY);
                pEntry->SetProperty(UI_PROPERTY_USE_PARAGRAPH_HEIGHT, PropertyOf(UI_PROPERTY_MIN), UI_PROPERTY_TYPE_PROPERTY);
                pEntry->m_iBorderBottom = 4;
            }
        }
    }
    g_bJournalShowsQuests = true;
    UI_JournalShowBookmarkButtons();
    pMenu->PerformLayout(1);
    if (bHadRequest) pMenu->TimingUpdate();
    UI_ScrollSetCurrent(pScroll, g_iUnknown7D3E18);
    UI_ScrollPane_UpdateScrollBars(pScroll);
    return true;
}
