// Two maps the UI code keeps, as far as the tree functions show. The name to
// id map (UI_LookUpID) is a string-keyed map; the other has a short key. Their
// value types are not known beyond their size, so short and int stand in.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>
#include <string>

typedef std::map<std::string, short> NameToIdMap;
typedef std::_Tree<std::string, std::pair<const std::string, short>, NameToIdMap::_Kfn,
                  std::less<std::string>, std::allocator<short> > NameToIdTree;

template<>
NameToIdTree::iterator NameToIdTree::erase(NameToIdTree::iterator kPosition) {
#include <game/locked_tree_erase.inl>
}

template class std::_Tree<std::string, std::pair<const std::string, short>, NameToIdMap::_Kfn,
                          std::less<std::string>, std::allocator<short> >;
template class std::map<std::string, short>;

typedef std::map<short, int> ShortKeyMap;
template class std::_Tree<short, std::pair<const short, int>, ShortKeyMap::_Kfn, std::less<short>,
                          std::allocator<int> >;
template class std::map<short, int>;
