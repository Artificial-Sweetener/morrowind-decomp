// Destructor for the UI's short-key tree. The iterator erase is in tree_erase.cpp.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>

typedef std::map<short, int> ShortKeyMap;
typedef std::_Tree<short, std::pair<const short, int>, ShortKeyMap::_Kfn,
                  std::less<short>, std::allocator<int> > ShortKeyTree;

template<>
ShortKeyTree::iterator ShortKeyTree::erase(ShortKeyTree::iterator kPosition);

// VC6 keeps the range erase's final begin() call at this inline depth.
#pragma inline_depth(2)
static inline ShortKeyTree::iterator FirstAfterRangeErase(ShortKeyTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline ShortKeyTree::iterator ShortKeyTree::erase(ShortKeyTree::iterator kFirst, ShortKeyTree::iterator kLast) {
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
ShortKeyTree::~_Tree() {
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

template class std::_Tree<short, std::pair<const short, int>, ShortKeyMap::_Kfn,
                          std::less<short>, std::allocator<int> >;
