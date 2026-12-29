// TES3::NonDynamicData: drawing on the world map.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/data_loader.h>
#include <game/texture.h>
#include <game/world_controller.h>
#include <game/world_map_image.h>

// The name that data_handler.h has for it.
class NiSourceTexture : public SourceTexture {
public:
    bool m_bStatic;     // +0x38: the pixels will not change
};

// NiSourceTexture's: whether a new texture goes to the renderer at once, and
// whether its pixels are let go of after that. This version never reads the
// second one. Working names.
extern bool g_bPreloadTextures;             // 0x007c4c90
extern bool g_bDestroyTexturePixels;        // 0x007c4c91

void DataLoader::DrawUnsavedMapParts(TES3File* pSaveGame) {   // 0x004c8b50
    if (!pSaveGame) return;
    IteratedList kUnsaved;
    for (unsigned int i = 0; i < m_uiActiveModCount; i++) {
        if (m_apActiveMods[i] != pSaveGame && !pSaveGame->HasMaster(m_apActiveMods[i]->m_szFileName)) {
            kUnsaved.AddTail(m_apActiveMods[i]);
        }
    }
    if (!kUnsaved.GetCount()) return;
    StlList::Node* pNode = m_pCells->GetHead();
    unsigned char* pucPixels = GetMapPixelData(this)->GetPixels(0);
    for (; pNode; pNode = m_pCells->GetNextNode(pNode)) {
        Landscape* pLand = ((Cell*)pNode->m_pData)->GetOrCreateLandscape();
        if (pLand) {
            for (IteratedList::Node* p = kUnsaved.GetFirst(); p; p = kUnsaved.GetNext()) {
                TES3File* pFile = (TES3File*)p->m_pData;
                if (pFile == pLand->GetSourceMod()) pLand->LoadWorldMapHeights(pucPixels);
            }
        }
    }
}

void NonDynamicData::CreateMapTexture() {   // 0x004c8070
    m_spMapTexture = 0;
    PixelData* pPixelData = new PixelData(MAP_SIZE, MAP_SIZE, PixelFormat(0), 1);
    pPixelData->MarkChanged();
    TextureFormatPreferences kPreferences;
    kPreferences.m_iPixelLayout = 2;
    kPreferences.m_iMipmaps = 0;
    kPreferences.m_iAlpha = 0;
    bool bOldPreload = g_bPreloadTextures;
    bool bOldDestroy = g_bDestroyTexturePixels;
    g_bPreloadTextures = false;
    g_bDestroyTexturePixels = false;
    m_spMapTexture = (NiSourceTexture*)CreateSourceTexture(pPixelData, &kPreferences);
    m_spMapTexture->m_bStatic = false;
    g_bPreloadTextures = bOldPreload;
    g_bDestroyTexturePixels = bOldDestroy;
}

// Which service a line on the map is for.
enum TravelKind {
    TRAVEL_SILT_STRIDER = 0,
    TRAVEL_GUILD_GUIDE = 1,
    TRAVEL_BOAT = 2
};

void MapPainter::DrawTravelLine(Cell* pFrom, Cell* pTo, int iKind) {   // 0x004c8750
    LightColor kColor(0.0f, 0.0f, 0.0f);
    if (!GetPrivateProfileIntA("Map", "Show Travel Lines", 0, ".\\Morrowind.ini")) return;
    switch (iKind) {
    case TRAVEL_BOAT:
        kColor.r = GetPrivateProfileIntA("Map", "Travel Boat Red", 238, ".\\Morrowind.ini");
        kColor.g = GetPrivateProfileIntA("Map", "Travel Boat Green", 230, ".\\Morrowind.ini");
        kColor.b = GetPrivateProfileIntA("Map", "Travel Boat Blue", 30, ".\\Morrowind.ini");
        break;
    case TRAVEL_GUILD_GUIDE:
        kColor.r = GetPrivateProfileIntA("Map", "Travel Magic Red", 238, ".\\Morrowind.ini");
        kColor.g = GetPrivateProfileIntA("Map", "Travel Magic Green", 230, ".\\Morrowind.ini");
        kColor.b = GetPrivateProfileIntA("Map", "Travel Magic Blue", 30, ".\\Morrowind.ini");
        break;
    case TRAVEL_SILT_STRIDER:
        kColor.r = GetPrivateProfileIntA("Map", "Travel Siltstrider Red", 238, ".\\Morrowind.ini");
        kColor.g = GetPrivateProfileIntA("Map", "Travel Siltstrider Green", 230, ".\\Morrowind.ini");
        kColor.b = GetPrivateProfileIntA("Map", "Travel Siltstrider Blue", 30, ".\\Morrowind.ini");
        break;
    }
    // The lines go from the middle of a cell to the middle of the other.
    int iFromX = (int)(pFrom->GetExteriorGridX() * MAP_CELL_SIZE + 256.0f) + 4;
    int iFromY = (int)(256.0f - pFrom->GetExteriorGridY() * MAP_CELL_SIZE) + 4;
    int iToX = (int)(pTo->GetExteriorGridX() * MAP_CELL_SIZE + 256.0f) + 4;
    int iToY = (int)(256.0f - pTo->GetExteriorGridY() * MAP_CELL_SIZE) + 4;
    float fX = iFromX;
    float fY = iFromY;
    float fStepX = iToX - iFromX;
    float fStepY = iToY - iFromY;
    int iSteps = abs((int)fStepX);
    int iDown = abs((int)fStepY);
    if (iSteps < iDown) iSteps = iDown;
    fStepX /= iSteps;
    fStepY /= iSteps;
    for (int i = 0; i < iSteps; i++) {
        SetMapPixel((int)fX, (int)fY, kColor);
        fX += fStepX;
        fY += fStepY;
    }
}

static inline unsigned int GetLevelSize(MapPixelData* pPixelData, int iLevel) {
    return pPixelData->m_puiOffsets[iLevel + 1] - pPixelData->m_puiOffsets[iLevel];
}

// Whether a pixel of the world map has one of the colours of the sea.
static inline bool IsSeaColor(const unsigned char* pucPixels, int iPixel) {
    return pucPixels[iPixel] >= 24 && pucPixels[iPixel] <= 38
        && pucPixels[iPixel + 1] >= 36 && pucPixels[iPixel + 1] <= 56
        && pucPixels[iPixel + 2] >= 33 && pucPixels[iPixel + 2] <= 51;
}

void MapPainter::DrawCellMapImage(Cell* pCell) {   // 0x004c81c0
    if (pCell->IsInterior()) return;
    int iLeft = (int)(pCell->GetExteriorGridX() * MAP_CELL_SIZE + 256.0f);
    int iTop = (int)(256.0f - pCell->GetExteriorGridY() * MAP_CELL_SIZE);
    if (iLeft >= 0 && iLeft < MAP_SIZE && iTop >= 0 && iTop < MAP_SIZE) {
        unsigned char* pucWorld = GetMapPixelData(this)->GetPixels(0);
        if (!pCell->m_pMapImage) return;
        SourceTexture* pTexture = (SourceTexture*)(NiRefObject*)pCell->m_pMapImage->m_spTexture;
        if (!pTexture) return;
        MapPixelData* pCellPixels = (MapPixelData*)pTexture->m_pPixelData;
        unsigned char* pucCell = pCellPixels->GetPixels(0);
        if (pucCell) {
            float fScale = g_pWorldController->m_iMapImageHeight / MAP_CELL_SIZE;
            int iWorldSize = GetLevelSize(GetMapPixelData(this), 0);
            int iCellSize = GetLevelSize(pCellPixels, 0);
            for (int iX = 0; iX < MAP_CELL_SIZE; iX++) {
                for (int iY = 0; iY < MAP_CELL_SIZE; iY++) {
                    int iWorldPixel = ((iTop + iY) * MAP_SIZE + iX + iLeft) * 3;
                    int iHeight = g_pWorldController->m_iMapImageHeight;
                    float fPixel = iHeight * iY;
                    fPixel += (iHeight + 1.0f) * 0.5f;
                    fPixel += iX;
                    int iCellPixel = (int)(fPixel * fScale * 4.0f);
                    if (iWorldPixel + 2 < iWorldSize && iCellPixel + 2 < iCellSize) {
                        if (!IsSeaColor(pucWorld, iWorldPixel)) {
                            pucWorld[iWorldPixel] = pucCell[iCellPixel];
                            pucWorld[iWorldPixel + 1] = pucCell[iCellPixel + 1];
                            pucWorld[iWorldPixel + 2] = pucCell[iCellPixel + 2];
                        }
                    }
                }
            }
            GetMapPixelData(this)->m_uiRevision++;
        }
    }
    if (!GetPrivateProfileIntA("General", "Create Maps Enable", 0, ".\\Morrowind.ini") || !g_pDataHandler->m_bCellTestRunning) {
        if (strlen(pCell->GetNameOrEmpty())) DrawCellMapMarker(pCell, 0);
    }
}
