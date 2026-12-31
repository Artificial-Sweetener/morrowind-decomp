// Explicit instantiations for the UI property and element layout maps.
#include <game/ui_property_tree.h>

template<>
void PropertyTree::_Init() {
    _Nodeptr pSentinel = _Buynode(0, _Black);
    _Nodeptr pSpare = pSentinel;
    {
        std::_Lockit kLock;
        if (_Nil == 0) {
            _Nil = pSentinel;
            pSpare = 0;
            _Left(pSentinel) = 0;
            _Right(_Nil) = 0;
        }
        ++_Nilrefs;
    }

    if (pSpare) {
        _Freenode(pSpare);
    }

    _Head = _Buynode(_Nil, _Red);
    _Size = 0;
    _Lmost() = _Head;
    _Rmost() = _Head;
}

template<>
PropertyTree::~_Tree() {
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

template class std::_Tree<Property, std::pair<const Property, PropertyEntry>, PropertyMap::_Kfn,
                          std::less<Property>, std::allocator<PropertyEntry> >;
template class std::map<Property, PropertyEntry>;

// A second small map whose tree functions the game has once for its element
// layout (four-byte key and value); the real key and value types are not
// known, so int stands in.
typedef std::map<int, int> IntMap;
template class std::_Tree<int, std::pair<const int, int>, IntMap::_Kfn, std::less<int>, std::allocator<int> >;
template class std::map<int, int>;
