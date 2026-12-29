// Landscape: the heights for the world map, kept in the land's record.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/texture.h>
#include <game/tes3_file.h>

bool Landscape::LoadWorldMapHeights(unsigned char* pucPixels) {   // 0x004cead0
    if (!pucPixels) return false;
    if (!m_uiFileOffset) return false;
    TES3File* pFile = GetSourceMod();
    if (!pFile->Reopen(0, false)) return false;
    if (!pFile->SetFilePointer(m_uiFileOffset)) {
        pFile->Close();
        return false;
    }
    if (pFile->GetFirstSubrecord() != 'DNAL') {
        pFile->Close();
        return false;
    }
    do {
        if (pFile->GetNextSubrecord() == 'MANW') {
            signed char acHeights[9 * 9];
            memset(acHeights, 0, sizeof(acHeights));
            if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(acHeights)) pFile->ReadChunkData(acHeights, sizeof(acHeights));
            PixelData* pPixelData = ((SourceTexture*)(NiSourceTexture*)g_pDataHandler->m_pNonDynamicData->m_spMapTexture)->m_pPixelData;
            DrawOnWorldMap(acHeights, pucPixels, pPixelData->m_puiOffsets[1] - pPixelData->m_puiOffsets[0]);
        }
    } while (pFile->HasNextSubrecord());
    return true;
}
