// Callers that inline NiTMapBase::RemoveAt include the definition here.
// The actor's power map calls the out-of-line instance in map_members.cpp.
#ifndef NI_TMAP_REMOVE_H
#define NI_TMAP_REMOVE_H

#include <ni/NiTMap.h>

template <class TKEY, class TVAL>
inline bool NiTMapBase<TKEY, TVAL>::RemoveAt(TKEY key) {
    unsigned int uiIndex = KeyToHashIndex(key);
    Item* pkItem = m_ppkHashTable[uiIndex];
    if (pkItem) {
        if (IsKeysEqual(key, pkItem->m_key)) {
            m_ppkHashTable[uiIndex] = pkItem->m_pkNext;
            ClearValue(pkItem);
            delete pkItem;
            m_uiCount--;
            return true;
        }
        Item* pkPrev = pkItem;
        Item* pkCurr = pkPrev->m_pkNext;
        while (pkCurr && !IsKeysEqual(key, pkCurr->m_key)) {
            pkPrev = pkCurr;
            pkCurr = pkCurr->m_pkNext;
        }
        if (pkCurr) {
            pkPrev->m_pkNext = pkCurr->m_pkNext;
            ClearValue(pkCurr);
            delete pkCurr;
            m_uiCount--;
            return true;
        }
    }
    return false;
}

#endif // NI_TMAP_REMOVE_H
