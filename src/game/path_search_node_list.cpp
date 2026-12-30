// std::list<PathSearchNode>.
#include <game/path_search.h>

// As in path_search_node.h, but without the getter: list::pop_front has the
// destructor inlined deeper than the path search does.
inline PathSearchNode::~PathSearchNode() {
    m_pChildren->clear();
    delete m_pChildren;
    m_pChildren = 0;
}

template class std::list<PathSearchNode>;
