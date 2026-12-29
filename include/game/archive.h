// TES3Archive: a BSA file (the class name is in the game's own strings), and
// the list of the archives in use. Other names are working names.
//
// After its header an archive has the size and place of each file, the offsets
// of their names, the names, the hashes of the names in rising order, and then
// the files.
#ifndef GAME_ARCHIVE_H
#define GAME_ARCHIVE_H

#include <game/critical_section.h>
#include <game/disk_file.h>
#include <game/stream.h>

class TES3ArchiveFile;
struct _FILETIME;

// What an archive finds a file by: one number for each half of its name. Upper
// and lower case are the same.
class FileNameHash {
public:
    FileNameHash(const char* pcName = 0) { Set(pcName); }
    void Set(const char* pcName);                  // 0x00494380
    // Less than, equal to or greater than 0, as in the archive's order.
    int Compare(const FileNameHash& rOther) const {
        int iOrder = 0;
        if (m_uiFirst < rOther.m_uiFirst) {
            iOrder = -1;
        } else if (m_uiFirst > rOther.m_uiFirst) {
            iOrder = 1;
        } else if (m_uiSecond < rOther.m_uiSecond) {
            iOrder = -1;
        } else if (m_uiSecond > rOther.m_uiSecond) {
            iOrder = 1;
        }
        return iOrder;
    }

    unsigned int m_uiFirst;                        // +0x00
    unsigned int m_uiSecond;                       // +0x04
};

class TES3Archive : public TES3::Stream {
public:
    struct Entry {
        unsigned int m_uiSize;                     // +0x00
        unsigned int m_uiStart;                    // +0x04: in the archive; 0 for a file not to be used
    };

    TES3Archive(const char* pcPath);               // 0x00493730
    virtual ~TES3Archive();                        // 0x00493a70
    // pcName is only for the check for two names with the same hash.
    bool FindFile(const FileNameHash& rHash, unsigned int* puiIndex, const char* pcName);   // 0x00493b20
    TES3ArchiveFile* GetArchiveFile(unsigned int uiIndex);                                  // 0x00493cd0
    // Stops using the files that are newer in the Data Files folder.
    void DropOldFiles();                                                                    // 0x00493dd0
    // The same for one folder and those in it.
    void DropOldFilesInFolder(const char* pcFolder, const _FILETIME* pArchiveTime);         // 0x00493f70

    // Null when the names are not kept.
    const char* GetFileName(unsigned int uiIndex) const {
        return m_pcNames ? m_pcNames + m_piNameOffsets[uiIndex] : 0;
    }

    char m_acPath[0x80];                           // +0xB0
    unsigned int m_uiHashStart;                    // +0x130
    int m_iFileCount;                              // +0x134
    unsigned int m_uiLastFound;                    // +0x138
    DiskFile* m_pFile;                             // +0x13C
    Entry* m_pEntries;                             // +0x140
    FileNameHash* m_pHashes;                       // +0x144
    char* m_pcNames;                               // +0x148: one after another; null when not needed
    int* m_piNameOffsets;                          // +0x14C
    TES3Archive* m_pNext;                          // +0x150
    CriticalSection m_kLock;                       // +0x154
};
MW_ASSERT_OFFSET(TES3Archive, m_pNext, 0x150);
MW_ASSERT_SIZE(TES3Archive, 0x178);

class ArchiveList {
public:
    ArchiveList();                                 // 0x00493490 (folded)
    ~ArchiveList();                                // 0x004934a0
    bool Add(const char* pcPath);                  // 0x004934d0
    // The file is no longer taken from its archive.
    bool DropFile(const char* pcName);             // 0x00493580
    // Both look in pArchive first, or else where the last file was.
    TES3ArchiveFile* OpenFile(const char* pcName, TES3Archive* pArchive);   // 0x00493600
    bool HasFile(const char* pcName, TES3Archive* pArchive);                // 0x004936a0

    TES3Archive* m_pFirst;                         // +0x00: the last one added
    TES3Archive* m_pLastUsed;                      // +0x04
};

#endif // GAME_ARCHIVE_H
