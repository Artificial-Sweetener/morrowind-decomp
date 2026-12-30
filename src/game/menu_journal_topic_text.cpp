// The journal's text for one topic or quest.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/dialogue.h>
#include <game/font.h>
#include <game/quest.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

extern char* g_pcJournalTopicText;         // 0x007d3e1c: working name
extern unsigned int g_uiJournalTextSize;   // 0x007d3e20: working name

int GetGameLanguage();                     // 0x004678f0: working name

static inline void GrowJournalText(unsigned int uiLength) {
    if (uiLength >= g_uiJournalTextSize) {
        g_uiJournalTextSize += 0x400;
        g_pcJournalTopicText = (char*)realloc(g_pcJournalTopicText, g_uiJournalTextSize);
    }
}

// Each response as "speaker, "text"", with the speaker as a link when it is a
// topic too. Language 2 has a colon after the speaker.
void UI_BuildJournalTopicText(Dialogue* pTopic) {
    free(g_pcJournalTopicText);
    g_uiJournalTextSize = 0x400;
    g_pcJournalTopicText = (char*)malloc(g_uiJournalTextSize);
    sprintf(g_pcJournalTopicText, "<FONT COLOR=\"9F0000\">%s</FONT><BR>", pTopic->GetTopicName());
    for (IteratedList::Node* pNode = pTopic->m_kInfos.GetFirst(); pNode; pNode = pTopic->m_kInfos.GetNext()) {
        DialogueInfo* pInfo = (DialogueInfo*)pNode->m_pData;
        if (pInfo && pInfo->m_pFirstHeardFrom) {
            const char* pcName = pInfo->m_pFirstHeardFrom->GetName();
            Dialogue* pNameTopic = g_pDataHandler->m_pNonDynamicData->FindDialogue(pcName);
            char* pcBuffer = g_kThreadSafeStringBuffer.Get();
            char cMark;
            switch (GetGameLanguage()) {
            case 2: cMark = ':'; break;
            default: cMark = ','; break;
            }
            if (pNameTopic) sprintf(pcBuffer, "%c%s%c%c \"", '@', pcName, '#', cMark);
            else sprintf(pcBuffer, "%s%c \"", pcName, cMark);
            GrowJournalText(strlen(g_pcJournalTopicText) + strlen(pcBuffer));
            strcat(g_pcJournalTopicText, pcBuffer);
            char* pcText = pInfo->GetText();
            ((Font*)g_pWorldController->m_apFonts[0])->SubstituteTextMacros(pInfo->m_pFirstHeardFrom, pcText);
            GrowJournalText(strlen(g_pcSubstitutedText) + strlen(g_pcJournalTopicText) + strlen("\"<P>\n"));
            strcat(g_pcJournalTopicText, g_pcSubstitutedText);
            strcat(g_pcJournalTopicText, "\"<P>\n");
        }
    }
}

// The quest's entries that are in the journal.
void UI_BuildJournalQuestText(Quest* pQuest) {
    free(g_pcJournalTopicText);
    g_uiJournalTextSize = 0x400;
    g_pcJournalTopicText = (char*)malloc(g_uiJournalTextSize);
    sprintf(g_pcJournalTopicText, "<FONT COLOR=\"9F0000\">%s</FONT><BR>", pQuest->m_pcName);
    for (IteratedList::Node* pNode = pQuest->m_kActiveInfos.GetFirst(); pNode; pNode = pQuest->m_kActiveInfos.GetNext()) {
        DialogueInfo* pInfo = (DialogueInfo*)pNode->m_pData;
        if (pInfo && pInfo->m_pFirstHeardFrom) {
            char* pcText = pInfo->GetText();
            ((Font*)g_pWorldController->m_apFonts[0])->SubstituteTextMacros(pInfo->m_pFirstHeardFrom, pcText);
            GrowJournalText(strlen(g_pcSubstitutedText) + strlen(g_pcJournalTopicText) + strlen("<P>\n"));
            strcat(g_pcJournalTopicText, g_pcSubstitutedText);
            strcat(g_pcJournalTopicText, "<P>\n");
        }
    }
}
