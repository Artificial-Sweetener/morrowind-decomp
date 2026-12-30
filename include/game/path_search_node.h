// The destructor of PathSearchNode, for the files that inline it.
// path_search_node_list.cpp has one of its own.
#ifndef GAME_PATH_SEARCH_NODE_H
#define GAME_PATH_SEARCH_NODE_H

#include <game/path_search.h>

inline PathSearchNode::~PathSearchNode() {
    GetChildren()->clear();
    delete m_pChildren;
    m_pChildren = 0;
}

#endif // GAME_PATH_SEARCH_NODE_H
