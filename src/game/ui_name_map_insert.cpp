// This instantiation uses the VC6 recipe without C++ exception handling.
// The name-map entry constructor is emitted by ui_lookup_maps.cpp.
#undef _MT
#include <map>
#include <string>

typedef std::map<std::string, short> NameToIdMap;
template class std::_Tree<std::string, std::pair<const std::string, short>, NameToIdMap::_Kfn,
                          std::less<std::string>, std::allocator<short> >;
