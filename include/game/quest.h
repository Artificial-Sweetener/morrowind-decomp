// TES3::Quest and the world controller's list of them (MWSE layout).
#ifndef GAME_QUEST_H
#define GAME_QUEST_H

#include <string.h>
#include <game/dialogue.h>
#include <game/iterated_list.h>
#include <game/object.h>

// A quest: the journal topics that share a "QuestName" text, which is the
// quest's name. Function names are working names unless marked.
class Quest : public BaseObject {
public:
    // Its constructor is only seen inline.
    Quest(const char* pcName, Dialogue* pTopic) {
        m_pcName = new char[strlen(pcName) + 1];
        strcpy(m_pcName, pcName);
        AddTopic(pTopic);
        m_kObjectType.m_iType = 'SEUQ';
    }
    virtual ~Quest();                                   // 0x00431de0
    virtual bool LoadObjectSpecific(TES3File* pFile);   // 0x04 (override): 0x00431f10
    virtual bool SaveRecordSpecific(TES3File* pFile);   // 0x08 (override): 0x00431e70

    void AddTopic(Dialogue* pTopic) {
        if (!HasTopic(pTopic)) m_kTopics.AddTail(pTopic);
    }
    bool HasTopic(Dialogue* pTopic) {
        for (IteratedList::Node* pNode = m_kTopics.GetFirst(); pNode; pNode = m_kTopics.GetNext()) {
            if (pNode->GetData() == pTopic) return true;
        }
        return false;
    }
    void AddActiveInfo(DialogueInfo* pInfo) {
        if (!HasActiveInfo(pInfo)) m_kActiveInfos.AddTail(pInfo);
    }
    bool HasActiveInfo(DialogueInfo* pInfo) {
        for (IteratedList::Node* pNode = m_kActiveInfos.GetFirst(); pNode; pNode = m_kActiveInfos.GetNext()) {
            if (pNode->GetData() == pInfo) return true;
        }
        return false;
    }
    bool IsStarted() { return (m_uiObjectFlags >> 7) & 1; }
    bool IsFinished() { return (m_uiObjectFlags >> 8) & 1; }
    const char* GetQuestName() { return m_pcName; }
    void SetStarted(bool bStarted) { SetFlag80(bStarted); }
    void SetFinished(bool bFinished) { SetFlag100(bFinished); }

    char* m_pcName;                    // +0x10
    IteratedList m_kTopics;            // +0x14: Dialogue*
    IteratedList m_kActiveInfos;       // +0x28: DialogueInfo*, the entries in the journal
};
MW_ASSERT_SIZE(Quest, 0x3C);

class QuestList {
public:
    // Finds the quests in the loaded journal topics.
    QuestList();                                        // 0x00431fc0
    ~QuestList();                                       // 0x00432200
    void SortByName();                                  // 0x00432280
    Quest* FindQuest(const char* pcName);               // 0x00432300
    // Adds pInfo to the entries of the quest that pTopic belongs to, and marks
    // the quest as started and, if the entry says so, finished or restarted.
    void AddActiveInfo(Dialogue* pTopic, DialogueInfo* pInfo);   // 0x00432350
    // Forgets the player's progress in every quest.
    void ResetAll();                                    // 0x004323f0
    // Works out the progress from the journal's text, for saved games that
    // have a journal but no quests.
    void RebuildFromJournal();                          // 0x00432430

    void AddQuest(Quest* pQuest) {
        if (!FindQuest(pQuest)) m_kQuests.AddTail(pQuest);
    }
    Quest* FindQuest(Quest* pQuest) {
        for (IteratedList::Node* pNode = m_kQuests.GetFirst(); pNode; pNode = m_kQuests.GetNext()) {
            Quest* pOther = (Quest*)pNode->GetData();
            if (pOther == pQuest) return pOther;
        }
        return 0;
    }

    IteratedList m_kQuests;            // +0x00: Quest*
};

#endif // GAME_QUEST_H
