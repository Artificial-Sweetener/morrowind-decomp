// Finding the quests in the journal topics, and the player's progress in the
// journal's text (0x00431fc0, 0x00432430).
#include <string.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting_ids.h>
#include <game/quest.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_SetLoadingText(const char* pcText);         // 0x005deef0

static inline bool IsLineBreak(const char* pcText, unsigned int i) {
    return pcText[i] == '<' && pcText[i + 1] == 'B' && pcText[i + 2] == 'R' && pcText[i + 3] == '>' && pcText[i + 4] == '\n';
}

static inline bool IsParagraph(const char* pcText, unsigned int i) {
    return pcText[i] == '<' && pcText[i + 1] == 'P' && pcText[i + 2] == '>' && pcText[i + 3] == '\n';
}

void QuestList::RebuildFromJournal() {
    const char* pcJournal = g_pWorldController->m_pJournalHTML->GetText();
    unsigned int uiLength = strlen(pcJournal);
    if (uiLength == 0) return;
    char* pcText = new char[uiLength + 1];
    char* pcEntry = 0;
    unsigned int uiDone = 0;
    unsigned int uiEntries = 0;
    strcpy(pcText, pcJournal);
    StripHyperlinkMarks(pcText);
    unsigned int i;
    for (i = 0; i < uiLength; i++) {
        if (IsLineBreak(pcText, i)) uiEntries++;
    }
    UI_SetLoadingText((const char*)g_pWorldController->GetGameSettingValue(GMST_sLoadingMessage5));
    UI_UpdateLoadingMenu(0.0f);
    // Each entry is the text between a line break and a paragraph.
    for (i = 0; i < uiLength; i++) {
        if (IsLineBreak(pcText, i)) {
            pcEntry = &pcText[i + 5];
        } else if (IsParagraph(pcText, i)) {
            uiDone++;
            UI_UpdateLoadingMenu((float)uiDone / uiEntries * 100.0f);
            pcText[i] = 0;
            bool bFound = false;
            for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode && !bFound; pNode = m_kQuests.GetNext()) {
                Quest* pQuest = (Quest*)pNode->GetData();
                for (IteratedList::Node* pTopicNode = pQuest->m_kTopics.GetFirst(); pTopicNode && !bFound; pTopicNode = pQuest->m_kTopics.GetNext()) {
                    Dialogue* pTopic = (Dialogue*)pTopicNode->GetData();
                    for (IteratedList::Node* pInfoNode = pTopic->m_kInfos.GetFirst(); pInfoNode && !bFound; pInfoNode = pTopic->m_kInfos.GetNext()) {
                        DialogueInfo* pInfo = (DialogueInfo*)pInfoNode->GetData();
                        const char* pcInfoText = pInfo->GetText();
                        if (pcInfoText && !_stricmp(pcEntry, pcInfoText)) {
                            AddActiveInfo(pTopic, pInfo);
                            bFound = true;
                        }
                    }
                }
            }
        }
    }
    UI_UpdateLoadingMenu(100.0f);
    delete pcText;
}
