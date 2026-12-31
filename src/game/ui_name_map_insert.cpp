// These instantiations use the VC6 recipe without C++ exception handling.
// The entry constructors are emitted by ui_lookup_maps.cpp and std_list_instances.cpp.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>
#include <string>

typedef std::map<std::string, short> NameToIdMap;
template class std::_Tree<std::string, std::pair<const std::string, short>, NameToIdMap::_Kfn,
                          std::less<std::string>, std::allocator<short> >;

typedef std::map<std::string, int> StringIntMap;
typedef std::_Tree<std::string, std::pair<const std::string, int>, StringIntMap::_Kfn,
                  std::less<std::string>, std::allocator<int> > StringIntTree;

template<>
StringIntTree::iterator StringIntTree::erase(StringIntTree::iterator kPosition) {
#include <game/locked_tree_erase.inl>
}

template class std::_Tree<std::string, std::pair<const std::string, int>, StringIntMap::_Kfn,
                          std::less<std::string>, std::allocator<int> >;
