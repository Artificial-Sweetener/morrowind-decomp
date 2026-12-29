// TES3::NonDynamicData: searching the interiors connected to a cell through
// their doors, one door further away at a time.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/iterated_list.h>
#include <game/reference.h>
#include <ni/NiPoint3.h>

static inline bool operator==(const NiPoint3& kFirst, const NiPoint3& kSecond) {
    return kFirst.x == kSecond.x && kFirst.y == kSecond.y && kFirst.z == kSecond.z;
}

static inline ReferenceList* GetDoorList(Cell* pCell, int iList) {
    switch (iList) {
    case 0: return &pCell->m_kPersistentRefs;
    case 1: return pCell->GetTemporaryRefs();
    }
    return 0;
}

static inline ReferenceList* GetReferenceList(Cell* pCell, int iList) {
    switch (iList) {
    case 0: return &pCell->m_kPersistentRefs;
    case 1: return pCell->GetTemporaryRefs();
    case 2: return &pCell->m_kActors;
    }
    return 0;
}

Cell* NonDynamicData::FindExteriorExit(Cell* pCell, NiPoint3* pPosition) {
    static IteratedList s_kVisitedCells;
    static int s_iDepth;
    Cell* pExit = 0;
    *pPosition = NiPoint3::ZERO;
    if (pCell) {
        s_iDepth++;
        s_kVisitedCells.AddTail(pCell);
        IteratedList kDestinations;
        for (int i = 0; i < 2; i++) {
            ReferenceList* pList = GetDoorList(pCell, i);
            if (pList) {
                for (Reference* pDoor = pList->GetHead(); pDoor && !pExit; pDoor = (Reference*)pDoor->GetNextInList()) {
                    PhysicalObject* pObject = pDoor->m_pBaseObject;
                    if (pObject->m_kObjectType.Get() != 'ROOD') continue;
                    TravelDestination* pDestination = (TravelDestination*)pDoor->GetAttachedTravelDestination();
                    if (!pDestination || !pDestination->m_pCell) continue;
                    if (!pDestination->m_pCell->IsInterior()) {
                        pExit = pDestination->m_pCell;
                        *pPosition = pDestination->m_pMarker->m_kPosition;
                    } else if (!s_kVisitedCells.Contains(pDestination->m_pCell)) {
                        kDestinations.AddTail(pDestination);
                    }
                }
            }
            if (pExit) break;
        }
        if (!pExit) {
            for (IteratedList::Node* p = kDestinations.GetFirst(); p; p = kDestinations.GetNext()) {
                TravelDestination* pDestination = (TravelDestination*)p->m_pData;
                pExit = FindExteriorExit(pDestination->m_pCell, pPosition);
                if (pExit) break;
            }
        }
        s_iDepth--;
    }
    if (!s_iDepth) s_kVisitedCells.RemoveAll();
    return pExit;
}

Reference* NonDynamicData::FindMarkerFromInterior(Cell* pCell, Static* pMarker) {
    static IteratedList s_kVisitedCells;
    static NiPoint3 s_kExitPosition;
    static int s_iDepth;
    Reference* pFound = 0;
    if (!s_iDepth) s_kExitPosition = NiPoint3::ZERO;
    if (pCell && pMarker) {
        s_iDepth++;
        s_kVisitedCells.AddTail(pCell);
        IteratedList kDestinations;
        for (int i = 0; i < 3; i++) {
            ReferenceList* pList = GetReferenceList(pCell, i);
            if (pList) {
                for (Reference* pReference = pList->GetHead(); pReference && !pFound; pReference = (Reference*)pReference->GetNextInList()) {
                    PhysicalObject* pObject = pReference->m_pBaseObject;
                    if (pObject == (PhysicalObject*)pMarker) {
                        pFound = pReference;
                    } else if (pObject->m_kObjectType.Get() == 'ROOD') {
                        TravelDestination* pDestination = (TravelDestination*)pReference->GetAttachedTravelDestination();
                        if (!pDestination || !pDestination->m_pCell) continue;
                        if (!pDestination->m_pCell->IsInterior()) {
                            if (s_kExitPosition == NiPoint3::ZERO) s_kExitPosition = pDestination->m_pMarker->m_kPosition;
                        } else if (!s_kVisitedCells.Contains(pDestination->m_pCell)) {
                            kDestinations.AddTail(pDestination);
                        }
                    }
                }
            }
            if (pFound) break;
        }
        if (!pFound) {
            for (IteratedList::Node* p = kDestinations.GetFirst(); p; p = kDestinations.GetNext()) {
                TravelDestination* pDestination = (TravelDestination*)p->m_pData;
                pFound = FindMarkerFromInterior(pDestination->m_pCell, pMarker);
                if (pFound) break;
            }
        }
        s_iDepth--;
    }
    if (!s_iDepth) {
        s_kVisitedCells.RemoveAll();
        if (!pFound && !(s_kExitPosition == NiPoint3::ZERO)) return FindNearestMarker(pMarker, &s_kExitPosition, true, -1);
    }
    return pFound;
}
