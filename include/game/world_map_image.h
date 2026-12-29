// The world map image, 512 pixels square with nine pixels to a cell.
#ifndef GAME_WORLD_MAP_IMAGE_H
#define GAME_WORLD_MAP_IMAGE_H

#include <game/data_handler.h>
#include <game/tes3_file.h>

// The parts of NiPixelData and NiSourceTexture the map uses, which ni/ does
// not lay out yet.
struct MapPixelData {
    unsigned char* GetPixels(int iLevel) { return m_pucPixels + m_puiOffsets[iLevel]; }
    unsigned int GetLevelSize(int iLevel) { return m_puiOffsets[iLevel + 1] - m_puiOffsets[iLevel]; }

    char m_pad00[0x2C];
    unsigned char* m_pucPixels;    // +0x2C
    char m_pad30[8];
    unsigned int* m_puiOffsets;    // +0x38: of each mipmap level
    char m_pad3C[8];
    unsigned int m_uiRevision;     // +0x44: counted up so the renderer reloads it
};

struct MapTexture {
    char m_pad00[0x34];
    MapPixelData* m_pPixelData;    // +0x34
};

enum {
    MAP_SIZE = 512,
    MAP_CELL_SIZE = 9
};

// The MAPH subrecord.
struct MapImageHeader {
    int m_iSize;                   // +0x00
    int m_iCellSize;               // +0x04
};

static inline MapPixelData* GetMapPixelData(NonDynamicData* pData) {
    return ((MapTexture*)(NiSourceTexture*)pData->m_spMapTexture)->m_pPixelData;
}

// Writes the map as an FMAP record, or as an XMAP one during a cell test.
inline bool WriteMapImage(NonDynamicData* pData, TES3File* pFile) {
    MapPixelData* pPixelData;
    if (pData->m_spMapTexture && (pPixelData = GetMapPixelData(pData)) != 0) {
        unsigned char* pucPixels = pPixelData->GetPixels(0);
        MapImageHeader kHeader;
        kHeader.m_iSize = MAP_SIZE;
        kHeader.m_iCellSize = MAP_CELL_SIZE;
        if (g_pDataHandler->m_bCellTestRunning) pFile->WriteRecordHeader(0x50414D58 /* XMAP */);
        else pFile->WriteRecordHeader(0x50414D46 /* FMAP */);
        pFile->WriteChunkData(0x4850414D /* MAPH */, &kHeader, sizeof(kHeader));
        pFile->WriteChunkData(0x4450414D /* MAPD */, pucPixels, MAP_SIZE * MAP_SIZE * 3);
        pFile->EndRecord();
    }
    return true;
}

#endif // GAME_WORLD_MAP_IMAGE_H
