// TES3Archive: reading a BSA file and finding files in it.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <game/archive.h>
#include <game/archive_file.h>

#define ARCHIVE_VERSION 0x100
#define ARCHIVE_HEADER_SIZE 12

extern char g_szTextures[];              // 0x00775a58

// Working names.
extern bool g_bUseArchiveNames;          // 0x00791b28: to compare files by their names, not by going through folders
extern bool g_bArchivesHaveNames;        // 0x00791b29
extern bool g_bCheckArchiveCollisions;   // 0x007c9f78
extern int g_iArchiveFilesDropped;       // 0x007c9f7c

TES3Archive::TES3Archive(const char* pcPath) {   // 0x00493730
    m_uiLastFound = (unsigned int)-1;
    m_uiHashStart = 0;
    m_iFileCount = 0;
    m_pFile = 0;
    m_pEntries = 0;
    m_pHashes = 0;
    m_pcNames = 0;
    m_piNameOffsets = 0;
    m_pNext = 0;
    strcpy(m_acPath, pcPath);
    m_pFile = new DiskFile(pcPath, 0, 0x2800);
    if (!m_pFile->IsGood()) return;
    int iVersion;
    m_pFile->Read(&iVersion, sizeof(iVersion));
    if (iVersion != ARCHIVE_VERSION) {
        delete m_pFile;
        m_pFile = 0;
        return;
    }
    m_pFile->Read(&m_uiHashStart, sizeof(m_uiHashStart));
    m_pFile->Read(&m_iFileCount, sizeof(m_iFileCount));
    if (m_uiHashStart == m_iFileCount * sizeof(Entry)) g_bArchivesHaveNames = false;
    m_pEntries = (Entry*)malloc(m_iFileCount * sizeof(Entry));
    m_pFile->Read(m_pEntries, m_iFileCount * sizeof(Entry));
    m_pHashes = new FileNameHash[m_iFileCount];
    if (g_bArchivesHaveNames) {
        if (g_bUseArchiveNames || g_bCheckArchiveCollisions) {
            m_pcNames = (char*)malloc(m_uiHashStart - m_iFileCount * sizeof(Entry));
            m_piNameOffsets = new int[m_iFileCount];
            m_pFile->Read(m_piNameOffsets, m_iFileCount * sizeof(int));
            m_pFile->Read(m_pcNames, m_uiHashStart - m_iFileCount * (sizeof(Entry) + sizeof(int)));
        } else {
            m_pFile->Seek(m_iFileCount * sizeof(int), SEEK_CUR);
            m_pFile->Seek(m_uiHashStart - m_iFileCount * (sizeof(Entry) + sizeof(int)), SEEK_CUR);
        }
    }
    m_pFile->Read(m_pHashes, m_iFileCount * sizeof(FileNameHash));
    m_uiHashStart += ARCHIVE_HEADER_SIZE;
    for (int i = 0; i < m_iFileCount; i++) m_pEntries[i].m_uiStart += m_uiHashStart + m_iFileCount * sizeof(FileNameHash);
    DropOldFiles();
    if (m_pcNames && !g_bCheckArchiveCollisions) {
        free(m_pcNames);
        m_pcNames = 0;
        delete[] m_piNameOffsets;
        m_piNameOffsets = 0;
    }
}

TES3Archive::~TES3Archive() {   // 0x00493a70
    if (m_pEntries) free(m_pEntries);
    delete m_pFile;
    delete[] m_pHashes;
    if (m_pcNames) free(m_pcNames);
    delete[] m_piNameOffsets;
}

// NOT MATCHING YET (0x00493b20): the comparison of two hashes gives -1, 0 or 1 in
// a register in the original, which is tested again after the inlined code; ours
// jumps straight to the right branch. The rest has the original's structure. A
// result of type signed char stops that but adds a movsx. Tried: ternaries, early
// returns, an enum, a result by reference, a two-step helper.
bool TES3Archive::FindFile(const FileNameHash& rHash, unsigned int* puiIndex, const char* pcName) {   // 0x00493b20
    m_kLock.Enter("TES3Archive::FindFile");
    FileNameHash kUnused;
    unsigned int uiLow = 0;
    unsigned int uiHigh = m_iFileCount;
    unsigned int uiIndex = m_uiLastFound;
    int iOrder;
    if (uiIndex >= uiHigh || (iOrder = rHash.Compare(m_pHashes[uiIndex])) != 0) {
        unsigned int uiHalf;
        do {
            uiHalf = (uiHigh - uiLow) / 2;
            uiIndex = uiLow + uiHalf;
            iOrder = rHash.Compare(m_pHashes[uiIndex]);
            if (iOrder == 0) break;
            if (iOrder > 0) {
                uiLow = uiIndex;
            } else {
                uiHigh = uiIndex;
            }
        } while (uiHalf);
    }
    if (iOrder == 0 && m_pEntries[uiIndex].m_uiStart) {
        *puiIndex = uiIndex;
        m_uiLastFound = uiIndex;
        if (pcName && g_bCheckArchiveCollisions) {
            const char* pcFound = GetFileName(uiIndex);
            if (pcFound && _stricmp(pcFound, pcName)) {
                char acText[0x400];
                sprintf(acText, "Collision between %s and %s", pcFound, pcName);
                MessageBoxA(0, acText, "Hash map collision between two files", 0);
                goto notFound;
            }
        }
        m_kLock.Leave();
        return true;
    }
notFound:
    m_kLock.Leave();
    return false;
}

TES3ArchiveFile* TES3Archive::GetArchiveFile(unsigned int uiIndex) {   // 0x00493cd0
    m_kLock.Enter("TES3Archive::GetArchiveFile");
    TES3ArchiveFile* pFile;
    unsigned int uiStart = m_pEntries[uiIndex].m_uiStart;
    if (uiStart) {
        pFile = new TES3ArchiveFile(m_pFile, uiStart, m_pEntries[uiIndex].m_uiSize);
        pFile->m_pLock = &m_kLock;
    } else {
        pFile = 0;
    }
    m_kLock.Leave();
    return pFile;
}

void TES3Archive::DropOldFiles() {   // 0x00493dd0
    struct _stat kArchive;
    WIN32_FIND_DATAA kData;
    char acPath[MAX_PATH];
    if (m_pcNames) {
        g_iArchiveFilesDropped = 0;
        if (_stat(m_acPath, &kArchive) == 0) {
            time_t iArchiveTime = kArchive.st_mtime;
            int i = m_iFileCount;
            while (i--) {
                strcpy(acPath, "Data Files\\");
                strcat(acPath, GetFileName(i));
                if (_stat(acPath, &kArchive) == 0 && kArchive.st_mtime > iArchiveTime) {
                    m_pEntries[i].m_uiStart = 0;
                    g_iArchiveFilesDropped++;
                }
            }
        }
    } else if (!GetPrivateProfileIntA("General", "TryArchiveFirst", 0, ".\\Morrowind.ini")) {
        memset(&kData, 0, sizeof(kData));
        g_iArchiveFilesDropped = 0;
        if (FindFirstFileA(m_acPath, &kData)) {
            FILETIME kTime = kData.ftLastWriteTime;
            DropOldFilesInFolder("Meshes", &kTime);
            DropOldFilesInFolder(g_szTextures, &kTime);
        }
    }
}

// Original bugs: the search is never closed, and a folder that does not exist
// is not noticed, as a failed search is not 0.
void TES3Archive::DropOldFilesInFolder(const char* pcFolder, const FILETIME* pArchiveTime) {   // 0x00493f70
    FileNameHash kHash;
    WIN32_FIND_DATAA kData;
    char acName[MAX_PATH];
    char acFolder[MAX_PATH];
    char acPattern[MAX_PATH];
    memset(&kData, 0, sizeof(kData));
    strcpy(acPattern, "Data Files\\");
    strcat(acPattern, pcFolder);
    strcat(acPattern, "\\*.*");
    HANDLE hSearch = FindFirstFileA(acPattern, &kData);
    if (hSearch) {
        do {
            if (kData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (kData.cFileName[0] != '.') {
                    strcpy(acFolder, pcFolder);
                    strcat(acFolder, "\\");
                    strcat(acFolder, kData.cFileName);
                    DropOldFilesInFolder(acFolder, pArchiveTime);
                }
            } else if (CompareFileTime(&kData.ftLastWriteTime, pArchiveTime) > 0) {
                strcpy(acName, pcFolder);
                strcat(acName, "\\");
                strcat(acName, kData.cFileName);
                kHash.Set(acName);
                unsigned int uiIndex;
                if (FindFile(kHash, &uiIndex, acName)) m_pEntries[uiIndex].m_uiStart = 0;
                g_iArchiveFilesDropped++;
            }
        } while (FindNextFileA(hSearch, &kData));
    }
}

#define TO_LOWER(cLetter) (isupper(cLetter) ? (cLetter) + ('a' - 'A') : (cLetter))

void FileNameHash::Set(const char* pcName) {   // 0x00494380
    m_uiFirst = 0;
    m_uiSecond = 0;
    if (pcName) {
        unsigned int uiLength = strlen(pcName);
        unsigned int uiShift = 0;
        unsigned int uiHalf = uiLength / 2;
        unsigned int i;
        for (i = 0; i < uiHalf; i++) {
            m_uiFirst ^= TO_LOWER(*pcName) << (uiShift & 0x1F);
            uiShift += 8;
            pcName++;
        }
        uiShift = 0;
        for (i = uiHalf; i < uiLength; i++) {
            unsigned int uiValue = isupper(*pcName) ? (*pcName + ('a' - 'A')) << (uiShift & 0x1F) : *pcName << (uiShift & 0x1F);
            uiShift += 8;
            m_uiSecond = _rotr(m_uiSecond ^ uiValue, uiValue & 0x1F);
            pcName++;
        }
    }
}
