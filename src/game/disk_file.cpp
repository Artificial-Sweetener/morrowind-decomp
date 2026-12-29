// DiskFile: a file that is opened when it is first used.
#include <string.h>
#include <game/disk_file.h>

extern "C" {
__declspec(dllimport) FILE* __cdecl fopen(const char* pcPath, const char* pcMode);
__declspec(dllimport) int __cdecl fclose(FILE* pFile);
__declspec(dllimport) long __cdecl ftell(FILE* pFile);
__declspec(dllimport) int __cdecl fseek(FILE* pFile, long lOffset, int iOrigin);
__declspec(dllimport) int __cdecl _access(const char* pcPath, int iMode);
}

static inline bool FileExists(const char* pcPath) {
    if (_access(pcPath, 0) == -1) return false;
    return true;
}

DiskFile::DiskFile(const char* pcPath, int iMode, unsigned int uiBufferSize) {   // 0x004754f0
    m_iMode = iMode;
    m_bReadOnly = iMode == 0;
    m_uiBufferSize = uiBufferSize;
    m_iUnknown0C = 0;
    m_iUnknown10 = 0;
    m_pcBuffer = 0;
    m_pFile = 0;
    m_uiPosition = 0;
    if (strlen(pcPath) >= 260) {
        m_acPath[0] = 0;
    } else if (iMode == MODE_WRITE) {
        strcpy(m_acPath, pcPath);
        Open();
    } else {
        strcpy(m_acPath, pcPath);
    }
    if (m_bReadOnly) m_bGood = FileExists(m_acPath);
}

bool DiskFile::Exists() {   // 0x00475650
    return FileExists(m_acPath);
}

unsigned int DiskFile::GetFileSize() {   // 0x00475670
    long lSize = 0;
    Open();
    if (m_pFile) {
        long lPosition = ftell(m_pFile);
        fseek(m_pFile, 0, 2);
        lSize = ftell(m_pFile);
        fseek(m_pFile, lPosition, 0);
    }
    return lSize;
}

// A file to write that does not exist yet is made first, as "r+b" needs one.
bool DiskFile::Open() {   // 0x004756c0
    if (m_pFile) return true;
    m_iUnknown10 = 0;
    m_iUnknown0C = 0;
    m_pcBuffer = 0;
    const char* pcMode = m_bReadOnly ? "rb" : "r+b";
    m_pFile = fopen(m_acPath, pcMode);
    if (!m_pFile && m_iMode == MODE_WRITE) {
        m_pFile = fopen(m_acPath, "wb");
        if (m_pFile) fclose(m_pFile);
        m_pFile = fopen(m_acPath, pcMode);
    }
    if (m_pFile) {
        m_bGood = true;
        if (m_uiBufferSize > 0 && !m_pcBuffer) m_pcBuffer = new char[m_uiBufferSize];
    } else {
        m_bGood = false;
    }
    return m_bGood;
}

// In a file that is only read, going to a place becomes a relative step, which
// can stay within the buffer.
void DiskFile::Seek(unsigned int uiPosition, int iOrigin) {   // 0x00475770
    unsigned int uiNew;
    if (iOrigin == g_aiFileSeekOrigins[0]) {
        uiNew = uiPosition;
        if (m_bReadOnly) {
            iOrigin = g_aiFileSeekOrigins[1];
            uiPosition -= m_uiPosition;
        }
    } else if (iOrigin == g_aiFileSeekOrigins[1]) {
        uiNew = m_uiPosition + uiPosition;
    } else if (iOrigin == g_aiFileSeekOrigins[2]) {
        uiNew = GetFileSize() - uiPosition;
    } else {
        uiNew = m_uiPosition;
    }
    if (uiNew != m_uiPosition) {
        FileStream::Seek(uiPosition, iOrigin);
        m_uiPosition = uiNew;
    }
}

int DiskFile::Read(void* pBuffer, unsigned int uiSize) {   // 0x00475800
    if (!m_pFile) Open();
    int iCount = FileStream::Read(pBuffer, uiSize);
    m_uiPosition += iCount;
    return iCount;
}

unsigned int DiskFile::Write(const void* pBuffer, unsigned int uiSize) {   // 0x00475830
    int iCount = FileStream::Write(pBuffer, uiSize);
    m_uiPosition += iCount;
    return iCount;
}
