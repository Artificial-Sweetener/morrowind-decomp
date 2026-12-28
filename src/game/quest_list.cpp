// The list of quests (0x00432200-0x00432427).
#include <string.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/quest.h>

QuestList::QuestList() {
    IteratedList* pDialogues = g_pDataHandler->GetNonDynamicData()->m_pDialogues;
    for (IteratedList::Node* pNode = pDialogues->GetFirst(); pNode; pNode = pDialogues->GetNext()) {
        Dialogue* pTopic = (Dialogue*)pNode->GetData();
        if (pTopic->m_ucType != DIALOGUE_JOURNAL) continue;
        for (IteratedList::Node* pInfoNode = pTopic->m_kInfos.GetFirst(); pInfoNode; pInfoNode = pTopic->m_kInfos.GetNext()) {
            DialogueInfo* pInfo = (DialogueInfo*)pInfoNode->GetData();
            if (!pInfo->IsQuestName()) continue;
            const char* pcName = pInfo->GetText();
            if (!pcName) {
                ReportWarning("QuestName info in Journal \"%s\" has no name string.", pTopic->GetTopicName());
            } else {
                Quest* pQuest = FindQuest(pcName);
                if (pQuest) {
                    pQuest->AddTopic(pTopic);
                } else {
                    AddQuest(new Quest(pInfo->GetText(), pTopic));
                }
            }
            break;
        }
    }
    SortByName();
}

QuestList::~QuestList() {
    while (m_kQuests.GetFirst()) {
        Quest* pQuest = (Quest*)m_kQuests.GetFirst()->m_pData;
        delete pQuest;
        m_kQuests.RemoveData(pQuest);
    }
}

void QuestList::SortByName() {
    if (m_kQuests.m_uiCount <= 1) return;
    for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode; pNode = m_kQuests.GetNext()) {
        Quest* pFirst = (Quest*)pNode->GetData();
        for (IteratedList::Node* pOther = pNode->m_pNext; pOther; pOther = m_kQuests.GetNext()) {
            Quest* pQuest = (Quest*)pOther->GetData();
            if (_stricmp(pFirst->GetQuestName(), pQuest->GetQuestName()) > 0) {
                m_kQuests.SwapNodes(pNode, pOther);
                pFirst = pQuest;
            }
        }
        m_kQuests.m_pCursor = pNode;
    }
}

Quest* QuestList::FindQuest(const char* pcName) {
    for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode; pNode = m_kQuests.GetNext()) {
        Quest* pQuest = (Quest*)pNode->GetData();
        if (!_stricmp(pcName, pQuest->GetQuestName())) return pQuest;
    }
    return 0;
}

void QuestList::AddActiveInfo(Dialogue* pTopic, DialogueInfo* pInfo) {
    for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode; pNode = m_kQuests.GetNext()) {
        Quest* pQuest = (Quest*)pNode->GetData();
        if (pQuest->HasTopic(pTopic)) {
            pQuest->SetStarted(true);
            if (pInfo->IsQuestFinished()) {
                pQuest->SetFinished(true);
            } else if (pInfo->IsQuestRestart()) {
                pQuest->SetFinished(false);
            }
            pQuest->AddActiveInfo(pInfo);
            break;
        }
    }
}

void QuestList::ResetAll() {
    for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode; pNode = m_kQuests.GetNext()) {
        Quest* pQuest = (Quest*)pNode->GetData();
        pQuest->SetStarted(false);
        pQuest->SetFinished(false);
        pQuest->m_kActiveInfos.RemoveAll();
    }
}
