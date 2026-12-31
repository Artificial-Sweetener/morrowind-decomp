// DataHandler: marking the 3x3 around a cell before resuming the loader.
#include <windows.h>
#include <game/cell.h>
#include <game/critical_section.h>
#include <game/data_handler.h>
#include <game/debug.h>

// True when an exterior grid position is buffered or in the current 3x3.
static inline bool IsGridInMemory(DataHandler* pHandler, int iX, int iY) {
    if (pHandler->IsExteriorCellBuffered(iX, iY)) return true;
    int iFirstX = pHandler->m_iCentralGridX - 1;
    int iFirstY = pHandler->m_iCentralGridY - 1;
    if (iX < iFirstX) return false;
    if (iX >= iFirstX + 3) return false;
    if (iY < iFirstY) return false;
    bool bIn = iY < iFirstY + 3;
    return bIn;
}

// True when the interior cell buffer holds the cell.
static inline bool IsInteriorCellBuffered(DataHandler* pHandler, Cell* pCell) {
    for (unsigned int i = 0; i < g_uiInteriorCellBufferSize; i++) {
        if (pHandler->m_ppInteriorCellBuffer[i] == pCell) return true;
    }
    return false;
}

void DataHandler::PrepareGridAroundCell(Cell* pCell) {
    int iFirstX = pCell->GetExteriorGridX() - 1;
    int iFirstY = pCell->GetExteriorGridY() - 1;
    int x, y;
    for (x = 0; x < 3; x++) {
        for (y = 0; y < 3; y++) {
            Cell* pGridCell = m_pNonDynamicData->GetCellByGrid(iFirstX + x, iFirstY + y);
            if (!pGridCell) continue;
            bool bInMemory;
            if (!pGridCell->IsInterior()) {
                const bool bBuffered = IsGridInMemory(this, pGridCell->GetExteriorGridX(), pGridCell->GetExteriorGridY());
                bInMemory = bBuffered;
            } else {
                if (m_pCurrentInteriorCell == pGridCell) goto MarkLoaded;
                const bool bBuffered = IsInteriorCellBuffered(this, pGridCell);
                bInMemory = bBuffered;
            }
            if (bInMemory) {
            MarkLoaded:
                ExteriorCellData* pCellData = GetExteriorCellData(x, y);
                pCellData->m_iLoadingState = 1;
                pCellData->m_pCell = pGridCell;
            } else {
                ExteriorCellData* pCellData = GetExteriorCellData(x, y);
                pCellData->m_iLoadingState = 2;
                pCellData->m_pCell = pGridCell;
                pGridCell->GetOrCreateStaticObjectsRoot();
            }
        }
    }
    if (GetPrivateProfileIntA("General", "DontThreadLoad", 0, ".\\Morrowind.ini") == 1) return;
    m_pCriticalSection->Enter("TES::Resume_Thread");
    if (!m_bBackgroundThreadRunning) {
        SetThreadPriority(m_hBackgroundThread, g_iBackgroundThreadPriority);
        DebugTrace("Resuming Background Thread %d\n", m_hBackgroundThread);
        m_bBackgroundLoadCancelled = false;
        m_bBackgroundThreadRunning = true;
        m_pCriticalSection->Leave();
        ResumeThread(m_hBackgroundThread);
        m_bUpdateGridString = true;
        return;
    }
    m_pCriticalSection->Leave();
    m_bUpdateGridString = true;
}
