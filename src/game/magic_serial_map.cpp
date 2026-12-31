// Serial numbers map to spell instances. The iterator erase locks the
// relinking and rebalancing while its tree helpers stay unlocked.
#include <yvals.h>
#undef _MT
#include <game/tree_map.h>
#include <game/magic_instance.h>

typedef std::map<unsigned int, MagicSourceInstance*> SerialMap;
typedef std::_Tree<unsigned int, std::pair<const unsigned int, MagicSourceInstance*>, SerialMap::_Kfn,
                  std::less<unsigned int>, std::allocator<MagicSourceInstance*> > SerialTree;

template<>
SerialTree::iterator SerialTree::erase(SerialTree::iterator kPosition) {   // 0x00455dc0
    _Nodeptr pReplacement;
    _Nodeptr pSuccessor = (kPosition++)._Mynode();
    _Nodeptr pErased = pSuccessor;

    if (_Left(pSuccessor) == _Nil) {
        pReplacement = _Right(pSuccessor);
    } else if (_Right(pSuccessor) == _Nil) {
        pReplacement = _Left(pSuccessor);
    } else {
        pSuccessor = _Min(_Right(pSuccessor));
        pReplacement = _Right(pSuccessor);
    }

    {
        // Hold the CRT lock through relinking and rebalancing.
        std::_Lockit kLock;
        if (pSuccessor != pErased) {
            _Parent(_Left(pErased)) = pSuccessor;
            _Left(pSuccessor) = _Left(pErased);
            if (pSuccessor == _Right(pErased)) {
                _Parent(pReplacement) = pSuccessor;
            } else {
                _Parent(pReplacement) = _Parent(pSuccessor);
                _Left(_Parent(pSuccessor)) = pReplacement;
                _Right(pSuccessor) = _Right(pErased);
                _Parent(_Right(pErased)) = pSuccessor;
            }

            if (_Root() == pErased) {
                _Root() = pSuccessor;
            } else if (_Left(_Parent(pErased)) == pErased) {
                _Left(_Parent(pErased)) = pSuccessor;
            } else {
                _Right(_Parent(pErased)) = pSuccessor;
            }
            _Parent(pSuccessor) = _Parent(pErased);
            std::swap(_Color(pSuccessor), _Color(pErased));
            pSuccessor = pErased;
        } else {
            _Parent(pReplacement) = _Parent(pSuccessor);
            if (_Root() == pErased) {
                _Root() = pReplacement;
            } else if (_Left(_Parent(pErased)) == pErased) {
                _Left(_Parent(pErased)) = pReplacement;
            } else {
                _Right(_Parent(pErased)) = pReplacement;
            }
            if (_Lmost() == pErased) {
                if (_Right(pErased) == _Nil) {
                    _Lmost() = _Parent(pErased);
                } else {
                    _Lmost() = _Min(pReplacement);
                }
            }
            if (_Rmost() == pErased) {
                if (_Left(pErased) == _Nil) {
                    _Rmost() = _Parent(pErased);
                } else {
                    _Rmost() = _Max(pReplacement);
                }
            }
        }

        if (_Color(pSuccessor) == _Black) {
            while (pReplacement != _Root() && _Color(pReplacement) == _Black) {
                if (pReplacement == _Left(_Parent(pReplacement))) {
                    _Nodeptr pSibling = _Right(_Parent(pReplacement));
                    if (_Color(pSibling) == _Red) {
                        _Color(pSibling) = _Black;
                        _Color(_Parent(pReplacement)) = _Red;
                        _Lrotate(_Parent(pReplacement));
                        pSibling = _Right(_Parent(pReplacement));
                    }
                    if (_Color(_Left(pSibling)) == _Black && _Color(_Right(pSibling)) == _Black) {
                        _Color(pSibling) = _Red;
                        pReplacement = _Parent(pReplacement);
                    } else {
                        if (_Color(_Right(pSibling)) == _Black) {
                            _Color(_Left(pSibling)) = _Black;
                            _Color(pSibling) = _Red;
                            _Rrotate(pSibling);
                            pSibling = _Right(_Parent(pReplacement));
                        }
                        _Color(pSibling) = _Color(_Parent(pReplacement));
                        _Color(_Parent(pReplacement)) = _Black;
                        _Color(_Right(pSibling)) = _Black;
                        _Lrotate(_Parent(pReplacement));
                        break;
                    }
                } else {
                    _Nodeptr pSibling = _Left(_Parent(pReplacement));
                    if (_Color(pSibling) == _Red) {
                        _Color(pSibling) = _Black;
                        _Color(_Parent(pReplacement)) = _Red;
                        _Rrotate(_Parent(pReplacement));
                        pSibling = _Left(_Parent(pReplacement));
                    }
                    if (_Color(_Right(pSibling)) == _Black && _Color(_Left(pSibling)) == _Black) {
                        _Color(pSibling) = _Red;
                        pReplacement = _Parent(pReplacement);
                    } else {
                        if (_Color(_Left(pSibling)) == _Black) {
                            _Color(_Right(pSibling)) = _Black;
                            _Color(pSibling) = _Red;
                            _Lrotate(pSibling);
                            pSibling = _Left(_Parent(pReplacement));
                        }
                        _Color(pSibling) = _Color(_Parent(pReplacement));
                        _Color(_Parent(pReplacement)) = _Black;
                        _Color(_Left(pSibling)) = _Black;
                        _Rrotate(_Parent(pReplacement));
                        break;
                    }
                }
            }
            _Color(pReplacement) = _Black;
        }
    }

    _Destval(&_Value(pSuccessor));
    _Freenode(pSuccessor);
    --_Size;
    return kPosition;
}

// VC6 keeps the range erase's final begin() call at this inline depth.
#pragma inline_depth(2)
static inline SerialTree::iterator FirstAfterRangeErase(SerialTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline SerialTree::iterator SerialTree::erase(SerialTree::iterator kFirst, SerialTree::iterator kLast) {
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
SerialTree::~_Tree() {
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

template class std::_Tree<unsigned int, std::pair<const unsigned int, MagicSourceInstance*>, SerialMap::_Kfn,
                          std::less<unsigned int>, std::allocator<MagicSourceInstance*> >;
template class std::map<unsigned int, MagicSourceInstance*>;
