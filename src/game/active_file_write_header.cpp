// Writes the TES3 record at the start of a plugin or save file.
#include <windows.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <game/active_file.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/global_variable.h>
#include <game/language.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/world_controller.h>

PixelData* CaptureSaveScreenshot(const char* pcFileName);   // 0x004b4f80: working name

namespace {

struct SaveHeaderData {
    float m_fHealth;
    float m_fBaseHealth;
    float m_fGameHour;
    float m_fDay;
    float m_fMonth;
    float m_fYear;
    char m_szCell[64];
    float m_fDaysPassed;
    char m_szPlayer[32];
};
MW_ASSERT_SIZE(SaveHeaderData, 0x7C);

struct SaveScreenshotFormat {
    unsigned int m_uiRedMask;
    unsigned int m_uiGreenMask;
    unsigned int m_uiBlueMask;
    unsigned int m_uiAlphaMask;
    unsigned int m_uiBitsPerPixel;
};
MW_ASSERT_SIZE(SaveScreenshotFormat, 0x14);

static inline int WriteHeaderBytes(TES3File* pFile, const void* pData, unsigned int uiSize) {
    if (pFile->m_pIOObject->Write(pData, uiSize) < uiSize) {
        errno;
        pFile->m_iErrorCode = 10;
        ReportWarning("Write Error in TES file");
        return pFile->m_iErrorCode;
    }
    pFile->m_iErrorCode = 0;
    return 0;
}

// HEDR and the metadata chunks use the out-of-line block writer.
static inline int WriteHeaderChunk(TES3File* pFile, unsigned int uiTag, const void* pData, unsigned int uiSize) {
    SubrecordHeader kHeader;
    kHeader.m_uiTag = uiTag;
    kHeader.m_uiSize = uiSize;
    pFile->m_uiBytesWritten += uiSize + sizeof(kHeader);
    if (pFile->Write(&kHeader, sizeof(kHeader))) return pFile->m_iErrorCode;
    return pFile->Write(pData, uiSize);
}

// Snapshot of the renderer format, including the fields SCRD does not store.
struct ScreenshotPixelFormat {
    unsigned int m_uiKind;
    unsigned int m_uiRedMask;
    unsigned int m_uiGreenMask;
    unsigned int m_uiBlueMask;
    unsigned int m_uiAlphaMask;
    unsigned int m_uiBitsPerPixel;
    unsigned int m_uiUnknown18;
    unsigned int m_uiUnknown1C;
    explicit ScreenshotPixelFormat(const PixelFormat& kOther)
        : m_uiKind(kOther.m_aiUnknown00[0]), m_uiRedMask(kOther.m_aiUnknown00[1]), m_uiGreenMask(kOther.m_aiUnknown00[2]),
          m_uiBlueMask(kOther.m_aiUnknown00[3]), m_uiAlphaMask(kOther.m_aiUnknown00[4]), m_uiBitsPerPixel(kOther.m_aiUnknown00[5]),
          m_uiUnknown18(kOther.m_aiUnknown00[6]), m_uiUnknown1C(kOther.m_aiUnknown00[7]) {}
    ~ScreenshotPixelFormat() {}
};
MW_ASSERT_SIZE(ScreenshotPixelFormat, 0x20);

static inline const PixelFormat& GetPixelFormat(const PixelData* pData) {
    return *reinterpret_cast<const PixelFormat*>(pData->m_pad08);
}

static inline int WriteScreenshotFormatChunk(TES3File* pFile, const SaveScreenshotFormat& kScreenshotFormat) {
    SubrecordHeader kFormatHeader;
    kFormatHeader.m_uiTag = 'DRCS';
    kFormatHeader.m_uiSize = sizeof(kScreenshotFormat);
    pFile->m_uiBytesWritten += sizeof(kFormatHeader) + sizeof(kScreenshotFormat);
    int iResult = WriteHeaderBytes(pFile, &kFormatHeader, sizeof(kFormatHeader));
    if (!iResult) iResult = pFile->Write(&kScreenshotFormat, sizeof(kScreenshotFormat));
    return iResult;
}

static inline int WriteScreenshotPixelChunk(TES3File* pFile, const unsigned char* pucPixels, unsigned int uiPixelBytes) {
    SubrecordHeader kPixelsHeader;
    kPixelsHeader.m_uiTag = 'SRCS';
    kPixelsHeader.m_uiSize = uiPixelBytes;
    pFile->m_uiBytesWritten += sizeof(kPixelsHeader) + uiPixelBytes;
    int iResult = WriteHeaderBytes(pFile, &kPixelsHeader, sizeof(kPixelsHeader));
    if (!iResult) iResult = WriteHeaderBytes(pFile, pucPixels, uiPixelBytes);
    return iResult;
}

static inline SaveHeaderData* GetSaveHeaderData(char* pcData) {
    return (SaveHeaderData*)pcData;
}

}   // namespace

int ActiveFile::WriteHeader() {   // 0x004b54a0
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    unsigned int uiLanguage = (unsigned int)GetGameLanguage();
    unsigned int uiLanguageBits = uiLanguage << 24;
    m_uiFlags = (m_uiFlags & 0x00FFFFFF) | uiLanguageBits;
    m_uiHeaderFlags = m_uiFlags & 0xFF000031;

    m_pIOObject->Seek(0, g_aiFileSeekOrigins[0]);
    m_uiFileOffsetCurrentForm = m_pIOObject->GetPosition();
    RecordHeader* pHeader = &m_kWriteFormHeader;
    m_kWriteFormHeader.m_uiFlags = m_kCurrentFormHeader.m_uiFlags;
    m_uiBytesWritten = 0;
    m_uiFileOffsetNextForm = 0;
    m_uiCountFormBytesRead = 0;
    m_uiChunkBytesRead = 0;
    m_kWriteFormHeader.m_uiTag = '3SET';
    m_kWriteFormHeader.m_uiSize = 0;
    m_kWriteFormHeader.m_uiUnknown = 0;
    m_iErrorCode = WriteHeaderBytes(this, pHeader, sizeof(m_kWriteFormHeader));

    const unsigned int uiHeaderSize = sizeof(m_fVersion) + sizeof(m_uiHeaderFlags) +
                                      sizeof(m_szAuthor) + sizeof(m_szDescription) + sizeof(m_uiCountRecords);
    m_iErrorCode = WriteHeaderChunk(this, 'RDEH', &m_fVersion, uiHeaderSize);
    for (StlList::Node* pNode = m_pMasterNames->GetHead(); pNode; pNode = m_pMasterNames->GetNextNode(pNode)) {
        const char* pcMaster = (const char*)pNode->m_pData;
        if (pcMaster) {
            unsigned int uiNameSize = strlen(pcMaster) + 1;
            m_iErrorCode = WriteHeaderChunk(this, 'TSAM', pcMaster, uiNameSize);
            sprintf(pcPath, "Data Files\\%s", pcMaster);
            WIN32_FIND_DATAA kMasterData;
            HANDLE hFind = FindFirstFileA(pcPath, &kMasterData);
            if (hFind != INVALID_HANDLE_VALUE) FindClose(hFind);
            else memset(&kMasterData, 0, sizeof(kMasterData));
            ULARGE_INTEGER kMasterSize;
            kMasterSize.LowPart = kMasterData.nFileSizeLow;
            kMasterSize.HighPart = kMasterData.nFileSizeHigh;
            m_iErrorCode = WriteHeaderChunk(this, 'ATAD', &kMasterSize, sizeof(kMasterSize));
        }
    }

    if (g_pWorldController->GetMobilePlayer()) {
        memset(m_aSaveHeader, 0, sizeof(m_aSaveHeader));
        MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
        Statistic& kHealth = pPlayer->m_kHealth;
        GetSaveHeaderData(m_aSaveHeader)->m_fBaseHealth = kHealth.GetBase();
        GetSaveHeaderData(m_aSaveHeader)->m_fHealth = kHealth.GetCurrent();
        GetSaveHeaderData(m_aSaveHeader)->m_fGameHour = g_pWorldController->m_pGvarGameHour->m_fValue;
        GetSaveHeaderData(m_aSaveHeader)->m_fDay = g_pWorldController->m_pGvarDay->m_fValue;
        GetSaveHeaderData(m_aSaveHeader)->m_fMonth = g_pWorldController->m_pGvarMonth->m_fValue;
        GetSaveHeaderData(m_aSaveHeader)->m_fYear = g_pWorldController->m_pGvarYear->m_fValue;
        GetSaveHeaderData(m_aSaveHeader)->m_fDaysPassed = g_pWorldController->m_pGvarDaysPassed->m_fValue;
        Cell* pCell = g_pDataHandler->GetCurrentCell();
        if (pCell) strcpy(GetSaveHeaderData(m_aSaveHeader)->m_szCell, pCell->GetObjectID());
        strcpy(GetSaveHeaderData(m_aSaveHeader)->m_szPlayer, ((NPCInstance*)pPlayer->m_pNPCInstance)->m_pNPC->GetName());
        m_iErrorCode = WriteHeaderChunk(this, 'TDMG', m_aSaveHeader, sizeof(m_aSaveHeader));
    }

    PixelData* pScreenshot = CaptureSaveScreenshot(m_szFileName);
    if (pScreenshot) {
        ScreenshotPixelFormat kFormat(GetPixelFormat(pScreenshot));
        SaveScreenshotFormat kScreenshotFormat;
        kScreenshotFormat.m_uiRedMask = kFormat.m_uiRedMask;
        kScreenshotFormat.m_uiGreenMask = kFormat.m_uiGreenMask;
        kScreenshotFormat.m_uiBlueMask = kFormat.m_uiBlueMask;
        kScreenshotFormat.m_uiAlphaMask = kFormat.m_uiAlphaMask;
        kScreenshotFormat.m_uiBitsPerPixel = (unsigned char)kFormat.m_uiBitsPerPixel;
        m_iErrorCode = WriteScreenshotFormatChunk(this, kScreenshotFormat);

        unsigned char* pucPixels = pScreenshot->m_pucPixels + pScreenshot->m_puiOffsets[0];
        unsigned int uiPixelBytes = pScreenshot->m_puiOffsets[1] - pScreenshot->m_puiOffsets[0];
        m_iErrorCode = WriteScreenshotPixelChunk(this, pucPixels, uiPixelBytes);

        delete pScreenshot;
    }

    unsigned int uiRecordCount = m_uiCountRecords;
    m_kWriteFormHeader.m_uiSize = m_uiBytesWritten;
    m_uiCountRecords = uiRecordCount + 1;
    m_pIOObject->Seek(m_uiFileOffsetCurrentForm, g_aiFileSeekOrigins[0]);
    m_pIOObject->GetPosition();
    if (m_pIOObject->Write(&m_kWriteFormHeader, sizeof(m_kWriteFormHeader)) < sizeof(m_kWriteFormHeader)) {
        errno;
        m_iErrorCode = 10;
        ReportWarning("Write Error in TES file");
    } else {
        m_iErrorCode = 0;
    }
    return m_iErrorCode;
}
