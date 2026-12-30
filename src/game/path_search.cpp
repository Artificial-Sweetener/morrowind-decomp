// The path search: grid points to and from world coordinates, the nodes, and
// the points of the way that was found.
#include <game/path_search_node.h>
#include <stdlib.h>
#include <game/cell.h>
#include <game/iterated_list.h>
#include <ni/NiPoint3.h>

void AIPath::ToGridPoint(float fX, float fY, float fZ, PathGridPoint* pPoint) {
    pPoint->x = (int)fX;
    pPoint->y = (int)fY;
    pPoint->z = (int)fZ;
}

WorldPoint AIPath::ToWorld(const PathGridPoint* pPoint) {   // 0x00544eb0
    WorldPoint kResult;
    if (!m_bInterior) {
        kResult.x = (float)(pPoint->x + m_iOriginX);
        kResult.y = (float)(pPoint->y + m_iOriginY);
    } else {
        kResult.x = (float)pPoint->x;
        kResult.y = (float)pPoint->y;
    }
    kResult.z = (float)pPoint->z;
    return kResult;
}

void AIPath::EraseLists() {
    m_kOpenNodes.clear();
    m_kClosedNodes.clear();
    m_kNextNodes.clear();
    m_kPoints.clear();
}

void AIPath::Start(PathGrid* pGrid, Cell* pCell) {   // 0x00544920
    m_pPathGrid = pGrid;
    SetBounds(pCell);
    m_iOffsetX = 0;
    m_iOffsetY = 0;
    EraseLists();
    m_bFinished = false;
    m_bStarted = false;
}

PathSearchNode AIPath::FindNodeAtPoint(std::list<PathSearchNode>* pList, const PathSearchNode* pNode) {
    for (std::list<PathSearchNode>::iterator it = pList->begin(); it != pList->end(); ++it) {
        if (it->m_kPoint == pNode->m_kPoint) return *it;
    }
    return *pNode;
}

void AIPath::AddNodeIfMissing(const PathSearchNode* pNode) {
    for (std::list<PathSearchNode>::iterator it = m_kOpenNodes.begin(); it != m_kOpenNodes.end(); ++it) {
        if (it->m_kPoint == pNode->m_kPoint) return;
    }
    m_kOpenNodes.push_back(*pNode);
}

AIPath::~AIPath() {   // 0x005449f0
    EraseLists();
}

static inline void DeleteNodes(std::list<PathSearchNode>* pNodes) {
    pNodes->clear();
    delete pNodes;
}

void AIPath::BuildPoints(PathSearchNode* pGoal) {   // 0x00545830
    std::list<PathSearchNode>* pNodes = new std::list<PathSearchNode>;
    pNodes = TraceNodes(pNodes, pGoal);
    WorldPoint kPoint;
    while (pNodes->size()) {
        kPoint = NiPoint3::ZERO;
        kPoint = ToWorld(&pNodes->back().m_kPoint);
        pNodes->pop_back();
        AddPoint(kPoint);
    }
    kPoint = ToWorld(&m_kGoalNode.m_kPoint);
    AddPoint(kPoint);
    DeleteNodes(pNodes);
}

// A point of the grid whose position comes back as a WorldPoint, so that it is
// built right where it is passed on. Working name.
struct GridNode : public PathGridNode {
    WorldPoint GetPosition() const;   // 0x004f3120
};

// The constructor is out of line in path_search_node.cpp; AddNeighbors inlines it.
inline PathSearchNode::PathSearchNode() {
    m_iDistance = 0;
    m_iSteps = 0;
    m_iCost = GetSteps() + GetDistance();
    m_pChildren = new std::list<PathSearchNode>;
    m_kPoint.x = 0;
    m_kPoint.y = 0;
    m_kPoint.z = 0;
    m_kParentPoint.x = -1;
    m_kParentPoint.y = -1;
    m_kParentPoint.z = -1;
}

static inline GridNode* GetNode(IteratedList::Node* pNode) { return (GridNode*)pNode->GetData(); }

// A connection holds a pointer to the linked point's place in the grid.
static inline GridNode** GetLinkedNode(IteratedList::Node* pNode) { return (GridNode**)pNode->GetData(); }

static inline void RestoreCursor(IteratedList* pList, IteratedList::Node* pCursor) { pList->m_pCursor = pCursor; }

static inline int GetDistanceAlongAxes(const PathGridPoint& kPoint, int iX, int iY, int iZ) {
    return abs(kPoint.x - iX) + abs(kPoint.y - iY) + abs(kPoint.z - iZ);
}

void AIPath::AddNeighbors(PathSearchNode* pNode) {   // 0x005460d0
    GridNode* pFound = 0;
    PathSearchNode kNode;
    IteratedList* pNodes = &m_pPathGrid->m_kNodes;
    if (!pNodes)
        return;
    IteratedList::Node* pCursor = pNodes->m_pCursor;
    IteratedList::Node* p;
    for (p = pNodes->GetFirst(); p != pNodes->GetEnd(); p = pNodes->GetNext()) {
        pFound = GetNode(p);
        if (pFound) {
            ToGridPoint(pFound->GetPosition(), &kNode.m_kPoint);
            if (kNode == *pNode)
                break;
            pFound = 0;
        }
    }
    RestoreCursor(pNodes, pCursor);
    if (pFound) {
        IteratedList* pLinks = pFound->m_pConnections;
        pCursor = pLinks->m_pCursor;
        for (p = pLinks->GetFirst(); p != pLinks->GetEnd(); p = pLinks->GetNext()) {
            GridNode** ppLinked = GetLinkedNode(p);
            if (ppLinked) {
                ToGridPoint((*ppLinked)->GetPosition(), &kNode.m_kPoint);
                if (pNode->m_kPoint.x != kNode.m_kPoint.x || pNode->m_kPoint.y != kNode.m_kPoint.y ||
                    pNode->m_kPoint.z != kNode.m_kPoint.z) {
                    kNode.m_kParentPoint = pNode->m_kPoint;
                    kNode.SetSteps(pNode->m_iSteps + 1);
                    kNode.m_iDistance = GetDistanceAlongAxes(kNode.m_kPoint, m_kGoalNode.m_kPoint.x,
                                                             m_kGoalNode.m_kPoint.y, m_kGoalNode.m_kPoint.z);
                    kNode.m_iCost = kNode.m_iSteps + kNode.m_iDistance;
                    pNode->GetChildren()->push_back(kNode);
                }
            }
        }
        RestoreCursor(pLinks, pCursor);
    }
}
