// DataHandler: making room in the exterior cell buffer.
#include <game/cell.h>
#include <game/data_handler.h>

// The edge flag of a background-grid position.
static inline int GetGridEdge(int iX, int iY) {
    if (iX == 0) {
        if (iY == 0) return 0x10;
        return iY == 4 ? 0x20 : 4;
    }
    if (iX == 4) {
        if (iY == 0) return 0x40;
        return iY == 4 ? 0x80 : 8;
    }
    if (iY == 0) return 1;
    return iY == 4 ? 2 : 0;
}

bool DataHandler::ReleaseOldestExteriorCell(bool bOnlyWhenFull) {
    unsigned int i;
    int x, y;
    if (bOnlyWhenFull) {
        for (i = 9; i < g_uiExteriorCellBufferSize; i++) {
            if (!m_ppExteriorCellBuffer[i]) return false;
        }
    }
    int iFound = -1;
    i = 9;
    if (i < g_uiExteriorCellBufferSize) {
        do {
            Cell* pCell = m_ppExteriorCellBuffer[i];
            if (!pCell) continue;
            for (x = 0; x < 5; x++) {
                for (y = 0; y < 5; y++) {
                    if (m_apBackgroundLoadExteriorCellData[x * 5 + y]->m_pCell == pCell) goto Found;
                }
            }
            continue;
        Found:
            ExteriorCellData* pData = m_apBackgroundLoadExteriorCellData[x * 5 + y];
            if (!pData || !m_apBackgroundLoadExteriorCellData[x * 5 + y]->m_pCell) continue;
            if (!(GetGridEdge(x, y) & g_cGridEdgesKept) || !pData->m_pCell) {
                iFound = i;
                break;
            }
            int iGridX = pData->m_pCell->GetExteriorGridX() + (2 - m_iCentralGridX);
            int iGridY = pData->m_pCell->GetExteriorGridY() + (2 - m_iCentralGridY);
            if (iGridX != x || iGridY != y) {
                iFound = i;
                break;
            }
        } while (++i < g_uiExteriorCellBufferSize);
    }
    if (iFound == -1) return false;
    m_pNonDynamicData->ReleaseCell(m_ppExteriorCellBuffer[iFound]);
    Cell* pReleased = m_ppExteriorCellBuffer[iFound];
    for (x = 0; x < 5; x++) {
        for (y = 0; y < 5; y++) {
            if (m_apBackgroundLoadExteriorCellData[x * 5 + y]->m_pCell == pReleased) goto Release;
        }
    }
    goto Shift;
Release:
    if (m_apBackgroundLoadExteriorCellData[x * 5 + y]) g_ucGridEdgesLoading &= ~GetGridEdge(x, y);
Shift:
    m_bUpdateGridString = true;
    for (i = iFound; i < g_uiExteriorCellBufferSize - 1; i++) m_ppExteriorCellBuffer[i] = m_ppExteriorCellBuffer[i + 1];
    m_ppExteriorCellBuffer[g_uiExteriorCellBufferSize - 1] = 0;
    return true;
}
