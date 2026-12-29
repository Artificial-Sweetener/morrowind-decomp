// Landscape: drawing the land on the world map.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/landscape_geometry.h>
#include <game/stl_list.h>
#include <game/texture.h>

const int WORLD_MAP_SIZE = 512;
const int CELL_MAP_SIZE = 9;       // pixels, and heights, along a side of a cell

void Landscape::DrawOnWorldMap(const signed char* pcHeights, unsigned char* pucPixels, unsigned int uiSize) {   // 0x004ce800
    if (!pcHeights || !pucPixels) return;
    int iLeft = 256.0f + m_iGridX * CELL_MAP_SIZE;
    int iTop = 256.0f - m_iGridY * CELL_MAP_SIZE;
    if (iLeft < 0 || iLeft >= WORLD_MAP_SIZE || iTop < 0 || iTop >= WORLD_MAP_SIZE) return;
    for (int iX = 0; iX < CELL_MAP_SIZE; iX++) {
        for (int iY = 0; iY < CELL_MAP_SIZE; iY++) {
            unsigned int uiPixel = ((iTop + iY) * WORLD_MAP_SIZE + iX + iLeft) * 3;
            float fHeight = pcHeights[(CELL_MAP_SIZE - 1 - iY) * CELL_MAP_SIZE + iX] * 16;
            float fShade = fHeight * (1.0f / 2048.0f);
            if (uiPixel > uiSize) return;
            if (fShade > 1.0f) fShade = 1.0f;
            else if (fShade < -1.0f) fShade = -1.0f;
            NiColor kColor;
            if (fHeight < 0.0f) {
                NiColor kStep;
                kStep.r = fShade * 14.0f;
                kStep.g = fShade * 20.0f;
                kStep.b = fShade * 18.0f;
                kColor.r = kStep.r + 38.0f;
                kColor.g = kStep.g + 56.0f;
                kColor.b = kStep.b + 51.0f;
            } else if (fShade <= 0.3f) {
                if (fShade <= 0.1f) fShade = fShade * 8.0f;
                else fShade = fShade - 0.1f + 0.8f;
                NiColor kStep;
                kStep.r = fShade * 32.0f;
                kStep.g = fShade * 23.0f;
                kStep.b = fShade * 16.0f;
                kColor.r = 66.0f - kStep.r;
                kColor.g = 48.0f - kStep.g;
                kColor.b = 33.0f - kStep.b;
            } else {
                fShade = (fShade - 0.3f) * 1.428f;
                NiColor kStep;
                kStep.r = fShade * 29.0f;
                kStep.g = fShade * 20.0f;
                kStep.b = fShade * 12.0f;
                kColor.r = 34.0f - kStep.r;
                kColor.g = 25.0f - kStep.g;
                kColor.b = 17.0f - kStep.b;
            }
            pucPixels[uiPixel] = kColor.r;
            pucPixels[uiPixel + 1] = kColor.g;
            pucPixels[uiPixel + 2] = kColor.b;
            // The lowest bit of the red says whether it is land.
            if (fHeight < 0.0f) pucPixels[uiPixel] |= 1;
            else if (pucPixels[uiPixel] & 1) pucPixels[uiPixel] ^= 1;
        }
    }
}

void DrawWorldMap() {   // 0x004cebe0
    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    PixelData* pPixelData = ((SourceTexture*)(NiSourceTexture*)pData->m_spMapTexture)->m_pPixelData;
    unsigned char* pucPixels = pPixelData->m_pucPixels + pPixelData->m_puiOffsets[0];
    StlList::Node* pNode = pData->m_pCells->GetHead();
    if (!pucPixels) return;
    while (pNode) {
        Cell* pCell = (Cell*)pNode->m_pData;
        pNode = pNode->m_pNext;
        if (pCell && !pCell->IsInterior() && (pCell->GetModified() || pCell->GetCellModified())) {
            Landscape* pLand = pCell->GetOrCreateLandscape();
            pLand->LoadWorldMapHeights(pucPixels);
        }
    }
}
