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
        std::_Lockit kLock;
        // Splice the successor into the erased node's position when it has two children.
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

        // Restore the black height along the replacement path.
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

#endif // GAME_UI_PROPERTY_TREE_H
