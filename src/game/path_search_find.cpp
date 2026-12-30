// Search the cell grid from the closest start point to the closest goal point.
#include <game/path_search_node.h>
#include <stdlib.h>

// The constructor is out of line in path_search_node.cpp.
inline PathSearchNode::PathSearchNode() {
    SetDistance(0);
    SetSteps(0);
    SetCost(GetSteps() + GetDistance());
    m_pChildren = new std::list<PathSearchNode>;
    m_kPoint.x = 0;
    m_kPoint.y = 0;
    m_kPoint.z = 0;
    m_kParentPoint.x = -1;
    m_kParentPoint.y = -1;
    m_kParentPoint.z = -1;
}

static inline void EmptyNodes(std::list<PathSearchNode>* pNodes) {
    pNodes->erase(pNodes->begin(), pNodes->end());
}

static inline bool HasNode(const std::list<PathSearchNode>* pList, const PathSearchNode* pNode) {
    std::list<PathSearchNode>::const_iterator it;
    for (it = pList->begin(); it != pList->end(); ++it) {
        if (*it == *pNode) {
            return true;
        }
    }
    return false;
}

static inline void PushNode(std::list<PathSearchNode>* pNodes, const PathSearchNode& kNode) {
    pNodes->push_back(kNode);
}

static inline const PathSearchNode& FirstNode(std::list<PathSearchNode>* pNodes) {
    return *pNodes->begin();
}

static inline void InitStart(PathSearchNode* pNode, PathSearchNode* pStart) {
    pNode->m_kParentPoint = pStart->GetPoint();
    int iSteps = pStart->GetSteps() + 1;
    pNode->SetCost(pNode->GetDistance() + iSteps);
    pNode->SetSteps(iSteps);
}

static inline void ResetChildren(PathSearchNode* pNode) {
    std::list<PathSearchNode>* pList = pNode->GetChildren();
    pList->erase(pList->begin(), pList->end());
}

static inline void AddStart(AIPath* pPath, PathSearchNode* pRoot, PathSearchNode& kStart) {
    pPath->AddNeighbors(pRoot);
    PushNode(pRoot->GetChildren(), kStart);
    pPath->AddNodeIfMissing(pRoot);
}

bool AIPath::FindPath(int iFromX, int iFromY, int iFromZ, int iToX, int iToY, int iToZ) {   // 0x00545100
    PathSearchNode kStart;
    PathSearchNode kGoal;
    if (!m_bInterior) {
        bool bInBounds = iToX >= m_iOriginX && iToY >= m_iOriginY && iToX <= m_iExtentX && iToY <= m_iExtentY;
        if (!bInBounds) return false;
        m_kStartNode.m_kPoint.x = iFromX % 8192;
        if (m_kStartNode.m_kPoint.x < 0) {
            m_kStartNode.m_kPoint.x += 8192;
            m_iOffsetX = 8192;
        }
        m_kStartNode.m_kPoint.y = iFromY % 8192;
        if (m_kStartNode.m_kPoint.y < 0) {
            m_kStartNode.m_kPoint.y += 8192;
            m_iOffsetY = 8192;
        }
        m_kGoalNode.m_kPoint.x = iToX % 8192 + m_iOffsetX;
        m_kGoalNode.m_kPoint.y = iToY % 8192 + m_iOffsetY;
    } else {
        m_kStartNode.m_kPoint.x = iFromX;
        m_kStartNode.m_kPoint.y = iFromY;
        m_kGoalNode.m_kPoint.x = iToX;
        m_kGoalNode.m_kPoint.y = iToY;
    }
    m_kStartNode.m_kPoint.z = iFromZ;
    m_kGoalNode.m_kPoint.z = iToZ;

    // Keep these three coordinates local so VC6 accumulates the distance in ECX.
    int iGoalX = m_kGoalNode.m_kPoint.x;
    int iStartY = m_kStartNode.m_kPoint.y;
    int iGoalY = m_kGoalNode.m_kPoint.y;
    const int iDistance = abs(m_kStartNode.m_kPoint.x - iGoalX) + abs(iStartY - iGoalY) + abs(iFromZ - iToZ);
    m_kStartNode.m_iDistance = iDistance;
    std::list<PathSearchNode>* pChildren = m_kStartNode.m_pChildren;
    m_kStartNode.m_iCost = m_kStartNode.m_iDistance;
    m_kStartNode.m_bStart = true;
    m_kStartNode.SetSteps(0);
    EmptyNodes(pChildren);
    ResetChildren(&m_kGoalNode);

    bool bStart = FindClosestNode(&m_kStartNode, &kStart);
    if (bStart) {
        InitStart(&kStart, &m_kStartNode);
        AddStart(this, &m_kStartNode, kStart);
        if (kStart == m_kGoalNode) {
            BuildPoints(&kStart);
            return true;
        }
        bool bFound = FindClosestNode(&m_kGoalNode, &kGoal);
        if (!bFound) return false;

        while (m_kOpenNodes.size()) {
            kStart = FirstNode(&m_kOpenNodes);
            m_kClosedNodes.push_back(kStart);
            m_kOpenNodes.pop_front();
            if (kStart == kGoal) {
                BuildPoints(&kStart);
                break;
            }
            EmptyNodes(&m_kNextNodes);
            if (!kStart.GetChildren()->size()) AddNeighbors(&kStart);
            m_kNextNodes.assign(kStart.m_pChildren->begin(), kStart.m_pChildren->end());
            while (m_kNextNodes.size()) {
                m_kCurrentNode = m_kNextNodes.front();
                m_kNextNodes.pop_front();
                bool bClosed = HasNode(&m_kClosedNodes, &m_kCurrentNode);
                if (!HasNode(&m_kOpenNodes, &m_kCurrentNode) && !bClosed &&
                    !ListContainsPoint(&m_kOpenNodes, &m_kCurrentNode))
                    PushNode(&m_kOpenNodes, m_kCurrentNode);
            }
        }
    } else return false;
    if (!m_kPoints.size()) return false;
    return true;
}
