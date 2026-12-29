// TES3::NonDynamicData: the list of masters and plugins in Data Files.
#include <windows.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/stl_list.h>
#include <game/tes3_file.h>

#define FILE_KIND_COUNT 3   // masters, plugins and their maps

inline TES3File* NonDynamicData::GetGameFile(const char* pcName) {
    StlList::Node* p = m_pGameFiles->GetHead();
    if (pcName) {
        for (; p; p = m_pGameFiles->GetNextNode(p)) {
            TES3File* pFile = (TES3File*)p->m_pData;
            if (!_stricmp(pcName, pFile->m_szFileName)) return pFile;
        }
    }
    return 0;
}

// Takes the file off the list and deletes it; false when it is not listed.
static inline bool DeleteGameFile(NonDynamicData* pData, TES3File* pFile) {
    for (StlList::Node* p = pData->m_pGameFiles->GetHead(); p; p = pData->m_pGameFiles->GetNextNode(p)) {
        if (pFile == p->m_pData) {
            pData->m_pGameFiles->Remove(p);
            delete pFile;
            return true;
        }
    }
    return false;
}

int NonDynamicData::BuildFileList(const char* pcDataFilesPath) {
    char acPath[_MAX_PATH];
    WIN32_FIND_DATAA kFound;
    StlList::Node* pNode;
    lstrcpyA(m_szDataFilesPath, pcDataFilesPath);

    // Files that can no longer be read.
    pNode = m_pGameFiles->GetHead();
    while (pNode) {
        TES3File* pFile = (TES3File*)pNode->m_pData;
        pNode = m_pGameFiles->GetNextNode(pNode);
        if (pFile && pFile->ReadHeader()) {
            if (!DeleteGameFile(this, pFile)) ReportWarning("DataHandler: internal error");
        }
    }

    // New files.
    for (unsigned int uiKind = 0; uiKind < FILE_KIND_COUNT; uiKind++) {
        lstrcpyA(acPath, m_szDataFilesPath);
        switch (uiKind) {
        case 0: lstrcatA(acPath, "*.esm"); break;
        case 1: lstrcatA(acPath, "*.esp"); break;
        case 2: lstrcatA(acPath, "*.es?.map"); break;
        }
        HANDLE hFind = FindFirstFileA(acPath, &kFound);
        if (hFind == INVALID_HANDLE_VALUE) continue;
        do {
            if ((kFound.nFileSizeHigh || kFound.nFileSizeLow) && !GetGameFile(kFound.cFileName)) {
                g_pcAnimGroupListName = "buildFileList TES3FileList";
                TES3File* pFile = new TES3File(pcDataFilesPath, kFound.cFileName, 0);
                StlList::Node* p;
                for (p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
                    TES3File* pListed = (TES3File*)p->m_pData;
                    if ((pListed->GetFlag01() && pFile->GetFlag01()) || (!pListed->GetFlag01() && !pFile->GetFlag01())) {
                        if (CompareFileTime(&((WIN32_FIND_DATAA*)pListed->m_aFindData)->ftLastWriteTime, &kFound.ftLastWriteTime) < 0) continue;
                    } else if (!pFile->GetFlag01()) {
                        continue;
                    }
                    m_pGameFiles->MoveAfter(p, m_pGameFiles->InsertAfter(p, pFile));
                    break;
                }
                if (!p) m_pGameFiles->AddTail(pFile);
            }
        } while (FindNextFileA(hFind, &kFound));
        FindClose(hFind);
    }

    // Files that are gone.
    pNode = m_pGameFiles->GetHead();
    for (unsigned int i = 0; i < m_pGameFiles->GetCount() && pNode; i++) {
        TES3File* pFile = (TES3File*)pNode->m_pData;
        lstrcpyA(acPath, pFile->m_szPath);
        lstrcatA(acPath, pFile->m_szFileName);
        HANDLE hFind = FindFirstFileA(acPath, &kFound);
        if (hFind == INVALID_HANDLE_VALUE) {
            StlList::Node* pGone = pNode;
            pNode = m_pGameFiles->GetNextNode(pNode);
            m_pGameFiles->Remove(pGone);
            delete pFile;
        } else {
            pNode = m_pGameFiles->GetNextNode(pNode);
            FindClose(hFind);
        }
    }
    return 1;
}
