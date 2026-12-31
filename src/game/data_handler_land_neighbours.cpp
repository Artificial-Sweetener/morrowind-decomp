// DataHandler: telling each landscape of the 3x3 grid about its neighbours.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <ni/NiNode.h>

struct LandscapeGridPosition {
    int iX;
    int iY;
    int Index() const { return iX * 3 + iY; }
};

static inline void SetLoadedLandscapeNeighbours(DataHandler* pHandler, Landscape* (*aapNeighbours)[8],
                                                LandscapeGridPosition kPosition) {
    ExteriorCellData* pData = pHandler->m_apExteriorCellData[kPosition.Index()];
    if (!pData->m_iLoadingState || !pData->m_pCell) return;
    Landscape* pLand = pData->m_pCell->GetOrCreateLandscape();
    if (!pLand) return;
    Cell* pCell;
    if (kPosition.iX != 0) {
        pCell = pHandler->m_apExteriorCellData[kPosition.Index() - 3]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][3] = pCell->GetOrCreateLandscape();
        if (kPosition.iX == 2) goto VerticalNeighbours;
    }
    pCell = pHandler->m_apExteriorCellData[kPosition.Index() + 3]->m_pCell;
    if (pCell) aapNeighbours[kPosition.Index()][4] = pCell->GetOrCreateLandscape();
VerticalNeighbours:
    if (kPosition.iY != 2) {
        pCell = pHandler->m_apExteriorCellData[kPosition.Index() + 1]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][1] = pCell->GetOrCreateLandscape();
        if (kPosition.iY == 0) goto DiagonalNeighbours;
    }
    pCell = pHandler->m_apExteriorCellData[kPosition.Index() - 1]->m_pCell;
    if (pCell) aapNeighbours[kPosition.Index()][6] = pCell->GetOrCreateLandscape();
DiagonalNeighbours:
    if (aapNeighbours[kPosition.Index()][1] && aapNeighbours[kPosition.Index()][3]) {
        pCell = pHandler->m_apExteriorCellData[kPosition.Index() - 2]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][0] = pCell->GetOrCreateLandscape();
    }
    if (aapNeighbours[kPosition.Index()][1] && aapNeighbours[kPosition.Index()][4]) {
        pCell = pHandler->m_apExteriorCellData[kPosition.Index() + 4]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][2] = pCell->GetOrCreateLandscape();
    }
    if (aapNeighbours[kPosition.Index()][6] && aapNeighbours[kPosition.Index()][3]) {
        pCell = pHandler->m_apExteriorCellData[kPosition.Index() - 4]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][5] = pCell->GetOrCreateLandscape();
    }
    if (aapNeighbours[kPosition.Index()][6] && aapNeighbours[kPosition.Index()][4]) {
        pCell = pHandler->m_apExteriorCellData[(kPosition.iX + 1) * 3 + kPosition.iY - 1]->m_pCell;
        if (pCell) aapNeighbours[kPosition.Index()][7] = pCell->GetOrCreateLandscape();
    }
    pLand->SetNeighbours(aapNeighbours[kPosition.Index()]);
}

void DataHandler::UpdateLandscapeNeighbours() {
    if (!m_pNonDynamicData || m_pCurrentInteriorCell) return;
    Landscape* aapNeighbours[9][8];
    memset(aapNeighbours, 0, sizeof(aapNeighbours));
    for (int x = 0; x < 3; x++) {
        LandscapeGridPosition kPosition = { x, 0 };
        for (int y = 0; y < 3; y++) {
            kPosition.iY = y;
            SetLoadedLandscapeNeighbours(this, aapNeighbours, kPosition);
        }
    }
    m_pWorldLandscapeRoot->UpdateEffects();
    m_pWorldLandscapeRoot->UpdateProperties();
    m_pWorldLandscapeRoot->Update(0.0f, false, true);
}
