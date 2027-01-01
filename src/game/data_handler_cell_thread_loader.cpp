// DataHandler: moving to a neighbouring exterior cell, with the cells beyond
// the grid loaded ahead of time by the background thread.
#include <stdlib.h>
#include <windows.h>
#include <mmsystem.h>
#include <game/critical_section.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/point_argument.h>
#include <game/global_variable.h>
#include <game/util.h>
#include <game/water_controller.h>
#include <game/world_controller.h>
#include <ni/NiPoint3.h>

#define CELL_SHIFT 13
#define CELL_CENTER 0x1000
#define NO_CELL 0x7FFFFFFF
// How far from the centre of its cell the player is when an edge is loaded.
#define EDGE_LOAD_DISTANCE 0x800
// How far from the centre of the grid a new cell becomes the central one.
#define CELL_CHANGE_DISTANCE 5120.0f

// The pictures of the cells on the map (the class name is in the game's own
// strings). Other names are working names.
class MapTextureManager {
public:
    void ShiftCells(short sRows, short sColumns);                                      // 0x0041e100
    void DrawInteriorCell(Cell* pCell);                                                // 0x0041f680
    int DrawCell(unsigned short usRow, unsigned short usColumn, Cell* pCell, PointArgument kOffset, float fAngle,
                 int iUnknown);                                                        // 0x0041fea0
    void RefreshMapMenu();                                                             // 0x00420400
    void PrepareMapRender();                                                           // 0x00420db0
    void RepairMapRender();                                                            // 0x00421100
    void UpdateCellImages(int iCells);                                                 // 0x004214f0: one bit for each
};

#define MAP ((MapTextureManager*)g_pWorldController->m_pMapController)

// Methods that data_handler.h does not have, as more declarations there change
// the code of other files. Working names.
class CellThreadLoader : public DataHandler {
public:
    // Unloads the edge iDirection and moves the other two rows or columns over
    // it, for ShiftExteriorGrid to fill the opposite edge.
    void MoveExteriorGridCells(int iDirection);        // 0x004872a0
    // Starts loading an edge or corner of the background-load grid.
    void LoadGridEdge(int iEdge);                      // 0x0048f180
    // Drops the textures that only the map of textures still uses.
    void ReleaseUnusedTextures();                      // 0x0048d930
};

struct ExteriorSlot : public ExteriorCellData {
    Cell* GetCell();                                   // 0x0050fba0 (folded): m_pCell
};

#define LOADER ((CellThreadLoader*)this)
#define SLOT(iSlot) ((ExteriorSlot*)m_apExteriorCellData[iSlot])

// Marks an edge of the background-load grid as kept, then starts loading it.
static inline void KeepOrLoadGridEdge(CellThreadLoader* pLoader, int iPass, int iEdge) {
    if (iPass == 0) {
        g_cGridEdgesKept |= iEdge;
    } else {
        pLoader->LoadGridEdge(iEdge);
    }
}

// ResumeBackgroundThread, which the original inlines here.
static inline void StartBackgroundThread(DataHandler* pHandler) {
    pHandler->m_pCriticalSection->Enter("TES::Resume_Thread");
    if (!pHandler->m_bBackgroundThreadRunning) {
        SetThreadPriority((HANDLE)pHandler->m_hBackgroundThread, g_iBackgroundThreadPriority);
        DebugTrace("Resuming Background Thread %d\n", pHandler->m_hBackgroundThread);
        pHandler->m_bBackgroundLoadCancelled = false;
        pHandler->m_bBackgroundThreadRunning = true;
        pHandler->m_pCriticalSection->Leave();
        ResumeThread((HANDLE)pHandler->m_hBackgroundThread);
    } else {
        pHandler->m_pCriticalSection->Leave();
    }
}

int DataHandler::UpdateCellThreadLoader(const float* pfPosition) {   // 0x00486620
    if (!m_pNonDynamicData) return 0;
    int i;
    int iX = FloatToInt(pfPosition[0]) - (m_iCentralGridX << CELL_SHIFT) - CELL_CENTER;
    int iY = FloatToInt(pfPosition[1]) - (m_iCentralGridY << CELL_SHIFT) - CELL_CENTER;
    if (m_iCentralGridX == NO_CELL || m_iCentralGridY == NO_CELL) {
        iX = NO_CELL;
        iY = NO_CELL;
    }
    if (!m_pCurrentInteriorCell && m_abCellLoaderReady[0]) {
        g_cGridEdgesKept = 0;
        int iEdges = 0;
        if (iX < -EDGE_LOAD_DISTANCE) {
            iEdges = 4;
        } else if (iX > EDGE_LOAD_DISTANCE) {
            iEdges = 8;
        }
        if (iY < -EDGE_LOAD_DISTANCE) {
            iEdges |= 1;
        } else if (iY > EDGE_LOAD_DISTANCE) {
            iEdges |= 2;
        }
        if (iEdges) {
            for (int iPass = 0; iPass < 2; iPass++) {
                if (iEdges & 4) {
                    if (iEdges & 1) KeepOrLoadGridEdge(LOADER, iPass, 0x10);
                    if (iEdges & 2) KeepOrLoadGridEdge(LOADER, iPass, 0x20);
                }
                if (iEdges & 8) {
                    if (iEdges & 1) KeepOrLoadGridEdge(LOADER, iPass, 0x40);
                    if (iEdges & 2) KeepOrLoadGridEdge(LOADER, iPass, 0x80);
                }
                if (iEdges & 4) KeepOrLoadGridEdge(LOADER, iPass, 4);
                if (iEdges & 8) KeepOrLoadGridEdge(LOADER, iPass, 8);
                if (iEdges & 1) KeepOrLoadGridEdge(LOADER, iPass, 1);
                if (iEdges & 2) KeepOrLoadGridEdge(LOADER, iPass, 2);
            }
        }
    }
    float fX = (float)abs(iX);
    m_fDistanceToCellChangeX = CELL_CHANGE_DISTANCE - fX;
    float fY = (float)abs(iY);
    m_fDistanceToCellChangeY = CELL_CHANGE_DISTANCE - fY;
    if (fX < CELL_CHANGE_DISTANCE && fY < CELL_CHANGE_DISTANCE) {
        if (g_bCollisionUpdatePending) UpdateCollisionGroupsForActiveCells(false);
        return 0;
    }
    m_abCellLoaderReady[0] = true;
    g_pWorldController->RemoveExpiredCorpses(false);
    m_iCellChangeTime = timeGetTime();
    int iCellX = FloatToInt(pfPosition[0]) >> CELL_SHIFT;
    int iCellY = FloatToInt(pfPosition[1]) >> CELL_SHIFT;
    short sOldX = m_iCentralGridX;
    short sOldY = m_iCentralGridY;
    if (m_pCurrentInteriorCell) {
        m_iCentralGridX = iCellX;
        m_iCentralGridY = iCellY;
    } else {
        WaitForBackgroundThread(1, 0);
        if (iCellX > m_iCentralGridX) {
            LOADER->MoveExteriorGridCells(4);
            ShiftExteriorGrid(8, iCellX);
            m_bCellChanged = true;
        } else if (iCellX < m_iCentralGridX) {
            LOADER->MoveExteriorGridCells(8);
            ShiftExteriorGrid(4, iCellX);
            m_bCellChanged = true;
        }
        if (iCellY > m_iCentralGridY) {
            LOADER->MoveExteriorGridCells(1);
            ShiftExteriorGrid(2, iCellY);
            m_bCellChanged = true;
        } else if (iCellY < m_iCentralGridY) {
            LOADER->MoveExteriorGridCells(2);
            ShiftExteriorGrid(1, iCellY);
            m_bCellChanged = true;
        }
        g_ucGridEdgesLoading = 0;
        m_bUpdateGridString = true;
    }
    UpdateLandscapeNeighbours();
    if (FindCellInLoadingState(2, &iCellX, &iCellY, true)) {
        if (GetPrivateProfileIntA("General", "DontThreadLoad", 0, ".\\Morrowind.ini") != 1) {
            StartBackgroundThread(this);
            m_bUpdateGridString = true;
        }
        WaitForBackgroundThread(0, 0);
    }
    UpdateCollisionGroupsForActiveCells(false);
    LOADER->ReleaseUnusedTextures();
    m_pWaterController->SetCentralGrid(m_iCentralGridX, m_iCentralGridY);
    if (!m_pCurrentInteriorCell && g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f) {
        int iColumns = m_iCentralGridX - sOldX;
        int iRows = m_iCentralGridY - sOldY;
        if (iColumns <= 1 && iColumns >= -1 && iRows <= 1 && iRows >= -1) {
            int iDrawn = 0;
            MAP->PrepareMapRender();
            MAP->ShiftCells(-iRows, iColumns);
            while (m_iCentralGridX > sOldX) {
                int iColumn = 2;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(2 - i, iColumn, SLOT(iColumn * 3 + i)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    AddMobilesToCell(m_apExteriorCellData[iColumn * 3 + i]->m_pCell);
                    iDrawn |= 1 << ((2 - i) * 3 + iColumn);
                }
                iColumn = 1;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(2 - i, iColumn, SLOT(iColumn * 3 + i)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    iDrawn |= 1 << ((2 - i) * 3 + iColumn);
                }
                sOldX++;
            }
            while (m_iCentralGridX < sOldX) {
                int iColumn = 0;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(2 - i, iColumn, SLOT(iColumn * 3 + i)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    AddMobilesToCell(m_apExteriorCellData[iColumn * 3 + i]->m_pCell);
                    iDrawn |= 1 << ((2 - i) * 3 + iColumn);
                }
                iColumn = 1;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(2 - i, iColumn, SLOT(iColumn * 3 + i)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    iDrawn |= 1 << ((2 - i) * 3 + iColumn);
                }
                sOldX--;
            }
            while (m_iCentralGridY > sOldY) {
                int iRow = 0;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(iRow, i, SLOT(i * 3 + 2 - iRow)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    AddMobilesToCell(m_apExteriorCellData[i * 3 + 2 - iRow]->m_pCell);
                    iDrawn |= 1 << (iRow * 3 + i);
                }
                iRow = 1;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(iRow, i, SLOT(i * 3 + 2 - iRow)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    iDrawn |= 1 << (iRow * 3 + i);
                }
                sOldY++;
            }
            while (m_iCentralGridY < sOldY) {
                int iRow = 2;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(iRow, i, SLOT(i * 3 + 2 - iRow)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    AddMobilesToCell(m_apExteriorCellData[i * 3 + 2 - iRow]->m_pCell);
                    iDrawn |= 1 << (iRow * 3 + i);
                }
                iRow = 1;
                for (i = 0; i < 3; i++) {
                    MAP->DrawCell(iRow, i, SLOT(i * 3 + 2 - iRow)->GetCell(), NiPoint3::ZERO, 0.0f, 0);
                    iDrawn |= 1 << (iRow * 3 + i);
                }
                sOldY--;
            }
            MAP->UpdateCellImages(iDrawn);
            MAP->RepairMapRender();
            MAP->RefreshMapMenu();
        } else {
            RedrawMap();
        }
    } else if (g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f && m_bCellChanged) {
        MAP->PrepareMapRender();
        MAP->DrawInteriorCell(m_pCurrentInteriorCell);
        MAP->UpdateCellImages(0xFFFF);
        MAP->RepairMapRender();
        MAP->RefreshMapMenu();
        AddMobilesToCell(m_pCurrentInteriorCell);
    }
    UpdateAllLights();
    m_pNonDynamicData->CloseGameFiles();
    m_iCellChangeTime = timeGetTime() - m_iCellChangeTime;
    return 1;
}
