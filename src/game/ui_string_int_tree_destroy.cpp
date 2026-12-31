// Destruction for the string-to-integer UI tree. Keeping this in a separate
// unit preserves the inlining of string cleanup in the iterator erase.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>
#include <string>

typedef std::pair<const std::string, int> StringIntEntry;
typedef std::map<std::string, int> StringIntMap;
typedef std::_Tree<std::string, StringIntEntry, StringIntMap::_Kfn,
                  std::less<std::string>, std::allocator<int> > StringIntTree;

template<>
StringIntTree::iterator StringIntTree::erase(StringIntTree::iterator kPosition);

// Keep the final begin() and the pair destructor calls in the emitted code.
#pragma inline_depth(2)
static inline void DestroyStringIntEntry(StringIntEntry& rEntry) {
    rEntry.~StringIntEntry();
}

static inline StringIntTree::iterator FirstAfterRangeErase(StringIntTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline void StringIntTree::_Erase(_Nodeptr pNode) {
    for (_Nodeptr pNext = pNode; pNext != _Nil; pNode = pNext) {
        _Erase(_Right(pNext));
        pNext = _Left(pNext);
        DestroyStringIntEntry(_Value(pNode));
        _Freenode(pNode);
    }
}

template<>
inline StringIntTree::iterator StringIntTree::erase(StringIntTree::iterator kFirst, StringIntTree::iterator kLast) {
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
StringIntTree::~_Tree() {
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

template class std::_Tree<std::string, StringIntEntry, StringIntMap::_Kfn,
                          std::less<std::string>, std::allocator<int> >;
