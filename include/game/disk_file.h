// A file on disk, opened when it is first used (working name). The base class
// is NetImmerse's buffered file.
#ifndef GAME_DISK_FILE_H
#define GAME_DISK_FILE_H

#include <game/tes3_file.h>

typedef struct _iobuf FILE;

class DiskFile : public FileStream {
public:
    DiskFile();                                                            // 0x00475610
    // Opens the file at once only to write it.
    DiskFile(const char* pcPath, int iMode, unsigned int uiBufferSize);    // 0x004754f0
    virtual ~DiskFile();                                                   // 0x00 (override): 0x004755f0
    virtual int Read(void* pBuffer, unsigned int uiSize);                  // 0x08 (override): 0x00475800
    virtual unsigned int Write(const void* pBuffer, unsigned int uiSize);  // 0x0C (override): 0x00475830
    virtual void Seek(unsigned int uiPosition, int iOrigin);              // 0x10 (override): 0x00475770
    virtual bool Open();                                                   // 0x14 (override): 0x004756c0
    virtual unsigned int GetFileSize();                                    // 0x18 (override): 0x00475670
    virtual bool Exists();                                                 // 0x1C: 0x00475650

    // Working names, as are the fields.
    enum { MODE_WRITE = 1 };

    char* m_pcBuffer;            // +0x04
    unsigned int m_uiBufferSize; // +0x08
    int m_iUnknown0C;            // +0x0C
    int m_iUnknown10;            // +0x10
    FILE* m_pFile;               // +0x14
    int m_iMode;                 // +0x18: MODE_WRITE makes the file if there is none
    bool m_bGood;                // +0x1C
    char m_pad1D[3];
    bool m_bReadOnly;            // +0x20
    char m_acPath[0x107];        // +0x21
    unsigned int m_uiPosition;   // +0x128
    int m_iUnknown12C;           // +0x12C
};
MW_ASSERT_OFFSET(DiskFile, m_pFile, 0x14);
MW_ASSERT_OFFSET(DiskFile, m_uiPosition, 0x128);
MW_ASSERT_SIZE(DiskFile, 0x130);

#endif // GAME_DISK_FILE_H
