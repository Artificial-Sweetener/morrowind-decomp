// MagicInstanceController: taking casts out of the maps.
#include <game/magic_instance.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>

typedef MagicInstanceController::CasterMap CasterMap;
typedef std::_Tree<Reference*, std::pair<Reference* const, unsigned int>, CasterMap::_Kfn,
                  std::less<Reference*>, std::allocator<unsigned int> > CasterTree;

template<>
CasterTree::iterator CasterTree::erase(CasterTree::iterator kPosition) {   // 0x00456d10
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
static inline CasterTree::iterator FirstAfterRangeErase(CasterTree& rTree) {
    return rTree.begin();
}
#pragma inline_depth(8)

template<>
inline CasterTree::iterator CasterTree::erase(CasterTree::iterator kFirst, CasterTree::iterator kLast) {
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
CasterTree::~_Tree() {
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

// Takes a cast out of the map of who cast what.
static inline void EraseCaster(MagicInstanceController* pController, const MagicInstanceController::SerialMap::iterator& itCast) {
    MagicInstanceController::CasterMap::iterator it;
    for (it = pController->m_mapReferenceToSerial.begin(); it != pController->m_mapReferenceToSerial.end(); ++it) {
        if (it->second == itCast->first) {
            pController->m_mapReferenceToSerial.erase(it);
            break;
        }
    }
}

// Forgets a cast. What a one-use item or potion was used for goes with it: its
// data, and the object too when no file knows it. The original looks at what find
// gives without checking that there is such a cast.
void MagicInstanceController::RetireMagicBySerial(unsigned int uiSerial) {   // 0x00455070
    SerialMap::iterator it = m_mapSerialToInstance.find(uiSerial);
    if (it->first != uiSerial) return;

    EraseCaster(this, it);
    ItemMap::iterator itItem;
    for (itItem = m_mapItemDataToSerial.begin(); itItem != m_mapItemDataToSerial.end(); ++itItem) {
        if (itItem->second == it->first) {
            m_mapItemDataToSerial.erase(itItem);
            break;
        }
    }

    MagicSourceInstance* pSource = it->second;
    bool bUsedUp = false;
    if ((pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT
         && pSource->m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ONCE)
        || pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY) bUsedUp = true;
    if ((pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT
         && pSource->m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_STRIKE
         && pSource->m_kCastingItem.m_pObject
         && (pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_MOBILE_PROJECTILE
             || pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_AMMO))
        || bUsedUp) {
        delete pSource->m_kCastingItem.m_pItemData;
        pSource->m_kCastingItem.m_pItemData = 0;
        if (pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_MOBILE_PROJECTILE) {
            ((MobileProjectile*)pSource->m_kCastingItem.m_pObject)->m_ucFlagExpire = 1;
        }
        if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY && !pSource->m_kCastingItem.m_pObject->GetSourceMod()) {
            g_pDataHandler->GetNonDynamicData()->DeleteObject((Object*)pSource->m_kCastingItem.m_pObject);
            delete pSource->m_kCastingItem.m_pObject;
            pSource->m_kCastingItem.m_pObject = 0;
        }
    }
    delete it->second;
    m_mapSerialToInstance.erase(it);
}

template class std::_Tree<Reference*, std::pair<Reference* const, unsigned int>, CasterMap::_Kfn,
                          std::less<Reference*>, std::allocator<unsigned int> >;
