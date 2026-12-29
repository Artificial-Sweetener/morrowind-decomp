// TES3ArchiveFile: one file inside a BSA archive, read as a stream (the class
// name is in the game's own strings).
#ifndef GAME_ARCHIVE_FILE_H
#define GAME_ARCHIVE_FILE_H

#include <game/critical_section.h>
#include <game/disk_file.h>

class TES3ArchiveFile : public DiskFile {
public:
    TES3ArchiveFile(DiskFile* pArchive, unsigned int uiStart, unsigned int uiSize) {
        m_pArchive = pArchive;
        m_iStart = uiStart;
        m_iSize = uiSize;
        m_iPosition = 0;
        m_bGood = true;
        m_pLock = 0;
    }
    virtual ~TES3ArchiveFile();                               // 0x00 (override): 0x00494200
    virtual int Read(void* pBuffer, unsigned int uiSize);     // 0x08 (override): 0x00494250
    virtual void Seek(unsigned int uiPosition, int iOrigin);  // 0x10 (override): 0x004942d0
    virtual bool Open();                                      // 0x14 (override): 0x00494360
    virtual unsigned int GetFileSize();                       // 0x18 (override): 0x00494370
    virtual bool Exists();                                    // 0x1C (override): 0x00494350

    // Working names.
    CriticalSection* m_pLock;           // +0x130: of the archive, which its files share
    DiskFile* m_pArchive;               // +0x134: the file of the archive
    int m_iStart;                       // +0x138: in the archive
    int m_iSize;                        // +0x13C
    int m_iPosition;                    // +0x140: in this file
};
MW_ASSERT_OFFSET(TES3ArchiveFile, m_iPosition, 0x140);

#endif // GAME_ARCHIVE_FILE_H
