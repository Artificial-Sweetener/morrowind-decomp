// DataHandler: emptying the background-load grid.
#include <game/cell.h>
#include <game/data_handler.h>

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

static inline bool IsInteriorCellBuffered(DataHandler* pHandler, Cell* pCell) {
    for (unsigned int i = 0; i < g_uiInteriorCellBufferSize; i++) {
        if (pHandler->m_ppInteriorCellBuffer[i] == pCell) return true;
    }
    return false;
}

void DataHandler::ClearBackgroundLoadGrid() {
    g_ucGridEdgesLoading = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            ExteriorCellData* pData = m_apBackgroundLoadExteriorCellData[i * 5 + j];
            if (pData->m_iLoadingState >= 2 && pData->m_iLoadingState <= 4) {
                Cell* pCell = pData->m_pCell;
                if (pCell) {
                    bool bInMemory;
                    if (!pCell->IsInterior()) {
                        const bool bBuffered = IsGridInMemory(this, pCell->GetExteriorGridX(), pCell->GetExteriorGridY());
                        bInMemory = bBuffered;
                    } else {
                        if (m_pCurrentInteriorCell == pCell) goto ClearEntry;
                        const bool bBuffered = IsInteriorCellBuffered(this, pCell);
                        bInMemory = bBuffered;
                    }
                    if (!bInMemory) m_pNonDynamicData->ReleaseCell(pCell);
                }
            }
        ClearEntry:
            m_apBackgroundLoadExteriorCellData[i * 5 + j]->m_iLoadingState = 0;
        }
    }
    m_bUpdateGridString = true;
    for (int k = 0; k < m_iExteriorCellDataBufferSize; k++) m_pExteriorCellDataBuffer[k].SetLand(0);
}
