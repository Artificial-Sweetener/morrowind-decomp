// Recursive node deletion (_Erase) for six maps, compiled without exception unwinding.
// The last map uses stand-in types for its twelve-byte node payload.
#include <game/ui_property_tree.h>
#include <game/magic_instance.h>

typedef std::map<unsigned int, MagicSourceInstance* > Map0;                       // 0x00457320
template class std::_Tree<unsigned int, std::pair<unsigned int const, MagicSourceInstance* >, Map0::_Kfn,
                          std::less<unsigned int >, std::allocator<MagicSourceInstance* > >;

typedef std::map<ItemData*, unsigned int > Map1;                       // 0x004577c0
template class std::_Tree<ItemData*, std::pair<ItemData* const, unsigned int >, Map1::_Kfn,
                          std::less<ItemData* >, std::allocator<unsigned int > >;

typedef std::map<Reference*, unsigned int > Map2;                       // 0x00457bb0
template class std::_Tree<Reference*, std::pair<Reference* const, unsigned int >, Map2::_Kfn,
                          std::less<Reference* >, std::allocator<unsigned int > >;

typedef std::map<Property, PropertyEntry > Map3;                       // 0x0058b100
template class std::_Tree<Property, std::pair<Property const, PropertyEntry >, Map3::_Kfn,
                          std::less<Property >, std::allocator<PropertyEntry > >;

typedef std::map<short, int > Map4;                       // 0x0058bca0
typedef std::_Tree<short, std::pair<const short, int>, Map4::_Kfn,
                  std::less<short>, std::allocator<int> > ShortKeyTree;

template<>
ShortKeyTree::iterator ShortKeyTree::erase(ShortKeyTree::iterator kPosition) {   // 0x0058b8a0
#include <game/locked_tree_erase.inl>
}

template class std::_Tree<short, std::pair<short const, int >, Map4::_Kfn,
                          std::less<short >, std::allocator<int > >;

typedef std::pair<int, int> Map5Value;
typedef std::map<long, Map5Value> Map5;                   // 0x0058d810
typedef std::_Tree<long, std::pair<const long, Map5Value>, Map5::_Kfn,
                  std::less<long>, std::allocator<Map5Value> > LongKeyTree;

template<>
LongKeyTree::iterator LongKeyTree::erase(LongKeyTree::iterator kPosition) {
#include <game/locked_tree_erase.inl>
}

// VC6 keeps the range erase's final begin() call at this inline depth.
#pragma inline_depth(2)
static inline LongKeyTree::iterator FirstAfterRangeErase(LongKeyTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline LongKeyTree::iterator LongKeyTree::erase(LongKeyTree::iterator kFirst, LongKeyTree::iterator kLast) {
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
LongKeyTree::~_Tree() {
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

template class std::_Tree<long, std::pair<const long, Map5Value>, Map5::_Kfn,
                          std::less<long>, std::allocator<Map5Value> >;
