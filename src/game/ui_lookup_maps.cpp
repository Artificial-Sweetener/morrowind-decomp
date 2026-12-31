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

// VC6 keeps the range erase's final begin() call at this inline depth.
#pragma inline_depth(2)
static inline NameToIdTree::iterator FirstAfterRangeErase(NameToIdTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline NameToIdTree::iterator NameToIdTree::erase(NameToIdTree::iterator kFirst, NameToIdTree::iterator kLast) {
    if (size() == 0 || kFirst != begin() || kLast != end()) {
        while (kFirst != kLast) {
            erase(kFirst++);
        }
        return kFirst;
    }

    _Erase(_Root());
    _Root() = _Nil;
    _Size = 0;
    _Lmost() = _Head;
    _Rmost() = _Head;
    return FirstAfterRangeErase(*this);
}

template<>
NameToIdTree::~_Tree() {
    erase(begin(), end());
    _Freenode(_Head);
    _Head = 0;
    _Size = 0;

    _Nodeptr pLastSentinel = 0;
    {
        std::_Lockit kLock;
        if (--_Nilrefs == 0) {
            pLastSentinel = _Nil;
            _Nil = 0;
        }
    }

    if (pLastSentinel) {
        _Freenode(pLastSentinel);
    }
}

template class std::_Tree<std::string, std::pair<const std::string, short>, NameToIdMap::_Kfn,
                          std::less<std::string>, std::allocator<short> >;
template class std::map<std::string, short>;

typedef std::map<short, int> ShortKeyMap;
template class std::_Tree<short, std::pair<const short, int>, ShortKeyMap::_Kfn, std::less<short>,
                          std::allocator<int> >;
template class std::map<short, int>;
