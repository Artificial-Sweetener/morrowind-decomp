// TES3::NonDynamicData: finding the marker of a kind that is nearest to a place.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/reference.h>
#include <game/stl_list.h>
#include <ni/NiPoint3.h>

inline StlList::Node* NonDynamicData::FindExteriorCellNode(int iGridX, int iGridY) {
    for (StlList::Node* p = m_pCells->GetHead(); p; p = m_pCells->GetNextNode(p)) {
        Cell* pCell = (Cell*)p->m_pData;
        if (!pCell->IsInterior() && pCell->GetExteriorGridX() == iGridX && pCell->GetExteriorGridY() == iGridY) return p;
    }
    return 0;
}

inline Cell* NonDynamicData::GetCellByGrid(int iX, int iY) {
    StlList::Node* p = FindExteriorCellNode(iX, iY);
    return p ? (Cell*)p->m_pData : 0;
}

// Outdoors the search goes around the position in growing squares, until a
// whole square has no cells.
Reference* NonDynamicData::FindNearestMarker(Static* pMarker, const NiPoint3* pPosition, bool bOutdoorsOnly, int iMaxDistance) {
    if (!bOutdoorsOnly && g_pDataHandler->m_pCurrentInteriorCell) {
        return FindMarkerFromInterior(g_pDataHandler->m_pCurrentInteriorCell, pMarker);
    }
    int iSide = 0;
    int iX = (int)pPosition->x >> 13;
    int iY = (int)pPosition->y >> 13;
    Cell* pCell = GetCellByGrid(iX, iY);
    if (!pCell) return 0;
    Reference* pFound = pCell->FindReferenceOfObject((BaseObject*)pMarker, true);
    if (pFound) return pFound;
    int iCells = 1;   // seen on the last square
    while (iCells && iMaxDistance) {
        int i;
        iX--;
        iY--;
        iSide += 2;
        iCells = 0;
        for (i = 0; i < iSide; i++) {
            pCell = GetCellByGrid(iX, iY);
            if (pCell) {
                iCells++;
                pFound = pCell->FindReferenceOfObject((BaseObject*)pMarker, true);
                if (pFound) return pFound;
            }
            iX++;
        }
        for (i = 0; i < iSide; i++) {
            pCell = GetCellByGrid(iX, iY);
            if (pCell) {
                iCells++;
                pFound = pCell->FindReferenceOfObject((BaseObject*)pMarker, true);
                if (pFound) return pFound;
            }
            iY++;
        }
        for (i = 0; i < iSide; i++) {
            pCell = GetCellByGrid(iX, iY);
            if (pCell) {
                iCells++;
                pFound = pCell->FindReferenceOfObject((BaseObject*)pMarker, true);
                if (pFound) return pFound;
            }
            iX--;
        }
        for (i = 0; i < iSide; i++) {
            pCell = GetCellByGrid(iX, iY);
            if (pCell) {
                iCells++;
                pFound = pCell->FindReferenceOfObject((BaseObject*)pMarker, true);
                if (pFound) return pFound;
            }
            iY--;
        }
        if (iMaxDistance != -1) iMaxDistance--;
    }
    return 0;
}
