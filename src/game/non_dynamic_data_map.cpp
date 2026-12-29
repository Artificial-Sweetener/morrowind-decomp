// TES3::NonDynamicData: the world map image, 512 pixels square with nine
// pixels to a cell.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/data_loader.h>
#include <game/tes3_file.h>
#include <game/world_map_image.h>

bool NonDynamicData::SaveMapImage(TES3File* pFile) {
    return WriteMapImage(this, pFile);
}

bool NonDynamicData::LoadMapImage(TES3File* pFile, bool bSkipPixels) {
    MapImageHeader kHeader;
    unsigned int uiSubrecord = pFile->GetNextSubrecord();
    while (uiSubrecord) {
        switch (uiSubrecord) {
        case 0x4850414D /* MAPH */:
            pFile->ReadChunkData(&kHeader, sizeof(kHeader));
            if (kHeader.m_iSize != MAP_SIZE || kHeader.m_iCellSize != MAP_CELL_SIZE) return true;
            break;
        case 0x4450414D /* MAPD */:
            if (!bSkipPixels) {
                CreateMapTexture();
                pFile->ReadChunkData(GetMapPixelData(this)->GetPixels(0), MAP_SIZE * MAP_SIZE * 3);
                GetMapPixelData(this)->m_uiRevision++;
            }
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        uiSubrecord = pFile->GetNextSubrecord();
    }
    return true;
}

void NonDynamicData::DrawCellMapMarker(Cell* pCell, int iUnknown) {
    if (!pCell->IsInterior() && m_spMapTexture) {
        unsigned char* pucPixels = GetMapPixelData(this)->GetPixels(0);
        int iLeft = (int)(pCell->GetExteriorGridX() * MAP_CELL_SIZE + 256.0f);
        int iTop = (int)(256.0f - pCell->GetExteriorGridY() * MAP_CELL_SIZE);
        if (iLeft >= 0 && iLeft < MAP_SIZE && iTop >= 0 && iTop < MAP_SIZE) {
            for (int iX = 2; iX < 7; iX++) {
                for (int iY = 2; iY < 7; iY++) {
                    if (iX == 2 || iY == 2 || iX == 6 || iY == 6) {
                        int iPixel = ((iTop + iY) * MAP_SIZE + iX + iLeft) * 3;
                        pucPixels[iPixel] = 0xCA;
                        pucPixels[iPixel + 1] = 0xA5;
                        pucPixels[iPixel + 2] = 0x60;
                    }
                }
            }
            GetMapPixelData(this)->m_uiRevision++;
            *(unsigned char*)&pCell->m_uiCellFlags |= 0x20;
            pCell->SetObjectModified(true);
            pCell->SetObjectModified(true);   // the original calls it twice
        }
    }
}

void MapPainter::SetMapPixel(int iX, int iY, LightColor kColor) {
    if (iX >= 0 && iY >= 0 && iX < MAP_SIZE && iY < MAP_SIZE) {
        unsigned char* pucPixels = GetMapPixelData(this)->GetPixels(0);
        int iPixel = (iY * MAP_SIZE + iX) * 3;
        pucPixels[iPixel] = (unsigned char)kColor.r;
        pucPixels[iPixel + 1] = (unsigned char)kColor.g;
        pucPixels[iPixel + 2] = (unsigned char)kColor.b;
    }
}
