// ArchiveList: the BSA files in use.
#include <windows.h>
#include <game/archive.h>
#include <game/archive_file.h>
#include <game/asset_files.h>

ArchiveList::~ArchiveList() {   // 0x004934a0
    while (m_pFirst) {
        TES3Archive* pNext = m_pFirst->m_pNext;
        delete m_pFirst;
        m_pFirst = pNext;
    }
}

bool ArchiveList::Add(const char* pcPath) {   // 0x004934d0
    char acPath[MAX_PATH];
    if (ResolveAssetPath(pcPath, acPath)) {
        TES3Archive* pArchive = new TES3Archive(acPath);
        if (pArchive) {
            if (pArchive->m_iFileCount > 0) {
                pArchive->m_pNext = m_pFirst;
                m_pFirst = pArchive;
                return true;
            }
            delete pArchive;
        }
    }
    return false;
}

bool ArchiveList::DropFile(const char* pcName) {   // 0x00493580
    if (m_pFirst) {
        FileNameHash kHash(pcName);
        TES3Archive* pArchive = m_pLastUsed;
        if (!pArchive) pArchive = m_pFirst;
        while (pArchive) {
            unsigned int uiIndex;
            if (pArchive->FindFile(kHash, &uiIndex, pcName)) {
                pArchive->m_pEntries[uiIndex].m_uiStart = 0;
                m_pLastUsed = pArchive;
                return true;
            }
            pArchive = pArchive->m_pNext;
            if (!pArchive) break;
        }
        m_pLastUsed = m_pFirst;
    }
    return false;
}

TES3ArchiveFile* ArchiveList::OpenFile(const char* pcName, TES3Archive* pArchive) {   // 0x00493600
    if (!pArchive) pArchive = m_pLastUsed;
    if (!pArchive) pArchive = m_pFirst;
    TES3Archive* pOther = pArchive;
    if (pOther) {
        FileNameHash kHash(pcName);
        unsigned int uiIndex;
        do {
            if (pOther->FindFile(kHash, &uiIndex, pcName)) {
                m_pLastUsed = pOther;
                return pOther->GetArchiveFile(uiIndex);
            }
            pOther = pOther->m_pNext;
            if (!pOther) pOther = m_pFirst;
        } while (pOther != pArchive);
    }
    m_pLastUsed = m_pFirst;
    return 0;
}

bool ArchiveList::HasFile(const char* pcName, TES3Archive* pArchive) {   // 0x004936a0
    if (!pArchive) pArchive = m_pLastUsed;
    if (!pArchive) pArchive = m_pFirst;
    TES3Archive* pOther = pArchive;
    if (pOther) {
        FileNameHash kHash(pcName);
        unsigned int uiIndex;
        do {
            if (pOther->FindFile(kHash, &uiIndex, pcName)) {
                m_pLastUsed = pOther;
                return true;
            }
            pOther = pOther->m_pNext;
            if (!pOther) pOther = m_pFirst;
        } while (pOther != pArchive);
    }
    m_pLastUsed = m_pFirst;
    return false;
}
