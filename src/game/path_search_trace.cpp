// The way back through the path search's nodes.
#include <game/path_search_node.h>

// The constructor is out of line in path_search_node.cpp; here it is inlined.
inline PathSearchNode::PathSearchNode() {
    SetDistance(0);
    SetSteps(0);
    SetCost(GetSteps() + GetDistance());
    std::list<PathSearchNode>* pChildren = new std::list<PathSearchNode>;
    m_pChildren = pChildren;
    m_kParentPoint.x = -1;
    m_kParentPoint.y = -1;
    m_kParentPoint.z = -1;
    m_kPoint.x = 0;
    m_kPoint.y = 0;
    m_kPoint.z = 0;
}

static inline bool HasNode(const std::list<PathSearchNode>* pNodes, const PathSearchNode* pNode) {
    bool bFound = false;
    std::list<PathSearchNode>::const_iterator it;
    for (it = pNodes->begin(); it != pNodes->end(); ++it) {
        if (*it == *pNode) {
            bFound = true;
            break;
        }
    }
    return bFound;
}

std::list<PathSearchNode>* AIPath::TraceNodes(std::list<PathSearchNode>* pNodes, PathSearchNode* pNode) {
    pNodes->push_back(*pNode);
    PathSearchNode kNode;
    kNode.SetPoint(pNode->GetParent());
    if (HasNode(&m_kOpenNodes, &kNode)) {
        kNode = FindNodeAtPoint(&m_kOpenNodes, &kNode);
        pNodes = TraceNodes(pNodes, &kNode);
    } else if (HasNode(&m_kClosedNodes, &kNode)) {
        kNode = FindNodeAtPoint(&m_kClosedNodes, &kNode);
        pNodes = TraceNodes(pNodes, &kNode);
    }
    return pNodes;
}
