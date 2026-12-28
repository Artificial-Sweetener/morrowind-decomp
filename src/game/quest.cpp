// TES3::Quest (0x00431dc0-0x00431fbc).
#include <windows.h>
#include <game/quest.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/world_controller.h>

Quest::~Quest() {
    delete m_pcName;
    m_kTopics.RemoveAll();
    m_kActiveInfos.RemoveAll();
}

bool Quest::SaveRecordSpecific(TES3File* pFile) {
    WriteFileHeader(pFile);
    pFile->WriteChunkData('EMAN', m_pcName, lstrlenA(m_pcName) + 1);
    for (IteratedList::Node* pNode = m_kActiveInfos.GetFirst(); pNode; pNode = m_kActiveInfos.GetNext()) {
        DialogueInfo* pInfo = (DialogueInfo*)pNode->GetData();
        if (pInfo->LoadId()) pFile->WriteChunkData('ATAD', pInfo->GetId(), lstrlenA(pInfo->GetId()) + 1);
        pInfo->UnloadId();
    }
    pFile->EndRecord();
    return true;
}

bool Quest::LoadObjectSpecific(TES3File* pFile) {
    unsigned int uiTag = pFile->GetFirstSubrecord();
    char* pcID = g_kThreadSafeStringBuffer.Get();
    if (uiTag != 'SEUQ') return false;
    uiTag = pFile->GetNextSubrecord();
    while (uiTag) {
        if (uiTag == 'ATAD') {
            pFile->ReadChunkData(pcID, 0);
            for (IteratedList::Node* pNode = m_kTopics.GetFirst(); pNode; pNode = m_kTopics.GetNext()) {
                Dialogue* pTopic = (Dialogue*)pNode->GetData();
                DialogueInfo* pInfo = pTopic->FindInfo(pcID);
                if (pInfo) {
                    g_pWorldController->m_pJournalController->AddActiveInfo(pTopic, pInfo);
                    break;
                }
            }
        }
        if (!pFile->HasNextSubrecord()) break;
        uiTag = pFile->GetNextSubrecord();
    }
    return true;
}
