#ifndef GAME_UI_PROPERTY_TREE_H
#define GAME_UI_PROPERTY_TREE_H

// Include first in the translation units that emit property-map erase.
// Declare the CRT lock before disabling the tree helpers' own locks.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>
#include <game/ui.h>

typedef std::map<Property, PropertyEntry> PropertyMap;
typedef std::_Tree<Property, std::pair<const Property, PropertyEntry>, PropertyMap::_Kfn,
                  std::less<Property>, std::allocator<PropertyEntry> > PropertyTree;

template<>
inline PropertyTree::iterator PropertyTree::erase(PropertyTree::iterator kPosition) {   // 0x00589a50
#include <game/locked_tree_erase.inl>
}

#endif // GAME_UI_PROPERTY_TREE_H
