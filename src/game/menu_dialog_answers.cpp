// What is said in the dialogue menu: the lines of text, the answers to choose
// from and picking a topic (0x005bff00-0x005c0b00). Function names are working
// names.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/menu_dialog.h>
#include <game/string_buffer.h>

extern UI_ID g_idMenuDialog_header;                 // 0x007d34fe
extern UI_ID g_idMenuDialog_hyper;                  // 0x007d3468
extern UI_ID g_idMenuDialog_last_width;             // 0x007d34a8
extern UI_ID g_idMenuDialog_notify;                 // 0x007d34c0
extern UI_ID g_idMenuDialog_question;               // 0x007d3508
extern UI_ID g_idPartTextSelect_over_color;         // 0x007d834c
extern UI_ID g_idPartTextSelect_pressed_color;      // 0x007d8476

void UI_HypertextFactory(Element* pElement);         // 0x00640970: MWSE factoryHypertext
void UI_HyperTextReflow(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x00641730

const int MAX_ANSWER_LENGTH = 200;

// Reads a Choice command's text ("Yes" 1 "No" 2) and shows its answers.
void UI_AddDialogueChoices(Element* pMenu, const char* pcText) {
    int iLength = 0;
    int i = 0;
    bool bQuoted = false;
    char acAnswer[MAX_ANSWER_LENGTH + 1];
    char* pcGoodbye = g_kThreadSafeStringBuffer.Get();
    sprintf(pcGoodbye, "%s%s", (const char*)g_pWorldController->GetGameSettingValue(GMST_sGoodbye), ", 1");
    if (strcmp(pcText, pcGoodbye) == 0) g_bGoodbyeChoice = true;
    while (pcText[i]) {
        if (pcText[i] != '"') {
            if (pcText[i] > '/' && pcText[i] <= '9' && !bQuoted && pcText[i - 1] == ' ') {   // a digit
                int iAnswer = atoi(&pcText[i]);
                while (isdigit(pcText[i])) i++;
                UI_CreateResponseText(pMenu, acAnswer, RESPONSE_ANSWER, iAnswer);
                iLength = 0;
            } else if (bQuoted || (pcText[i] != ',' && pcText[i] != ' ')) {
                acAnswer[iLength++] = pcText[i];
                acAnswer[iLength] = 0;
                if (iLength == MAX_ANSWER_LENGTH) iLength = MAX_ANSWER_LENGTH - 1;
            }
        } else {
            bQuoted = !bQuoted;
            if (bQuoted) iLength = 0;
        }
        if (pcText[i]) i++;
    }
}

// Adds a line to the dialogue menu. The element passed is not used. MWSE name.
void UI_CreateResponseText(Element* pUnused, const char* pcText, int iType, int iAnswer) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (!pMenu) return;
    Element* pScroll = pMenu->FindChild(g_idMenuDialog_scroll_pane);
    Element* pPane = pScroll->FindChild(g_idPartScrollPane_pane);
    bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    pMenu->SetVisible(true);
    while (pPane->m_vChildren.size() > 20) delete pPane->m_vChildren[0];
    Element* pText;
    if (iType == RESPONSE_ANSWER) {
        bool bFirst = !pPane->FindChild(g_idMenuDialog_answer_block);
        pText = pPane->CreateWidget(g_idMenuDialog_answer_block, (int)UI_CreatePartTextSelect, 0);
        pText->SetText(pcText);
        pText->SetProperty(UI_PROPERTY_CLICK, (int)UI_DialogueAnswerClick, 0x20);
        UI_SetIntegerOf(pText, g_idMenuDialog_answer, iAnswer);
        if (bFirst) pText->m_iBorderTop = (int)UI_LineHeight();
        pText->SetPaletteColour(UI_PROPERTY_ANSWER_COLOR);
        UI_SetPropertyOf(pText, g_idPartTextSelect_over_color, UI_PROPERTY_ANSWER_OVER_COLOR);
        UI_SetPropertyOf(pText, g_idPartTextSelect_pressed_color, UI_PROPERTY_ANSWER_PRESSED_COLOR);
        UI_SetPropertyOf(pText, g_idPartTextSelect_idle_color, UI_PROPERTY_ANSWER_COLOR);
        pText->SetUnknown15C(0);
    } else if (iType == RESPONSE_QUESTION) {
        pText = pPane->CreateLabel(g_idMenuDialog_question, pcText, false, false);
        pText->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
        pText->SetUnknown15C(0);
    } else if (iType == RESPONSE_HEADER) {
        bool bFirst = !pPane->FindChild(g_idMenuDialog_hyper);
        pText = pPane->CreateLabel(g_idMenuDialog_header, pcText, false, false);
        pText->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
        if (!bFirst) pText->m_iBorderTop = (int)UI_LineHeight() / 2;
        pText->SetUnknown15C(0);
    } else if (iType == RESPONSE_NOTIFY) {
        pText = pPane->CreateLabel(g_idMenuDialog_notify, pcText, false, false);
        pText->SetPaletteColour(UI_PROPERTY_NOTIFY_COLOR);
        pText->SetUnknown15C(0);
        pText->m_iBorderTop = (int)UI_LineHeight();
    } else {
        pText = pPane->CreateWidget(g_idMenuDialog_hyper, (int)UI_HypertextFactory, 0);
        pText->SetText(pcText);
        pText->SetUnknown15C(0);
        UI_SetStandardProperty(pText, UI_PROPERTY_USE_PARAGRAPH_HEIGHT, UI_PROPERTY_FALSE, UI_PROPERTY_TYPE_PROPERTY);
        UI_HyperTextReflow(pText, UI_PROPERTY_UPDATE, 0, 0, pText);
        if (iType != RESPONSE_TEXT_ONLY) UI_UpdateTopicsList();
    }
    UI_SetIntegerOf(pText, g_idMenuDialog_last_width, -1);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    Element* pBar = pScroll->FindChild(g_idPartScrollPane_vert_scrollbar);
    UI_ScrollSetCurrent(pBar, 0x3FFFFFFF);   // to the end
    if (!bWaiting && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
}

// The response is used before the check for null, as in the original.
void UI_SelectDialogueLink(MobileActor* pActor, Dialogue* pTopic) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (!pMenu) return;
    if (pMenu->m_id == g_idMenuDialog) {
        if (pMenu->FindChild(g_idMenuDialog_answer_block) && !g_bGoodbyeChoice) return;
        UI_FindMenu(g_idMenuPersuasion);
    }
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return;
    bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    Element* pAnswered = UI_FindMenu(g_idMenuDialog);
    if (pAnswered) UI_SetIntegerOf(pAnswered, g_idMenuDialog_answer, -1);
    pMenu->SetProperty((Property)(unsigned short)g_idPartHyperText_dialog, (int)pTopic, 8);
    Reference* pSpeaker = pActor->m_pReference;
    DialogueInfo* pInfo = pTopic->GetFilteredInfo(pSpeaker->m_pBaseObject, pSpeaker, true);
    if (!pInfo) {
        Dialogue* pRefusals = GetDialogue(DIALOGUE_PERSUASION, PERSUASION_INFO_REFUSAL);
        pInfo = pRefusals->GetFilteredInfo(pSpeaker->m_pBaseObject, pSpeaker, true);
    }
    const char* pcText = pInfo->GetText();
    if (pInfo && pcText && strlen(pcText)) {
        const char* pcName = pTopic->GetTopicName();
        UI_ShowInDialogueMenu(pcName, RESPONSE_HEADER, 0);
        UI_CreateResponseText(pMenu, pcText, RESPONSE_TEXT_ONLY, 0);
    }
    if (!bWaiting) pMenu->PerformLayout(1);
    if (pInfo && pcText && strlen(pcText)) pInfo->RunScript(pSpeaker);
    UI_UpdateTopicsList();
}
