// Construction and traversal for NiTMapBase.
#ifndef NI_TMAP_UTILITIES_H
#define NI_TMAP_UTILITIES_H

#include <string.h>
#include <ni/NiTMap.h>

template <class TKEY, class TVAL>
inline NiTMapBase<TKEY, TVAL>::NiTMapBase(unsigned int uiHashSize) {
    m_uiHashSize = uiHashSize;
    m_uiCount = 0;
    m_ppkHashTable = new Item*[m_uiHashSize];
    memset(m_ppkHashTable, 0, m_uiHashSize * sizeof(Item*));
}

// The first item, or null when the map is empty.
template <class TKEY, class TVAL>
static inline NiTMapItem<TKEY, TVAL>* GetFirstMapItem(const NiTMapBase<TKEY, TVAL>& kMap) {
    for (unsigned int i = 0; i < kMap.m_uiHashSize; i++) {
        if (kMap.m_ppkHashTable[i]) return kMap.m_ppkHashTable[i];
    }
    return 0;
}

// Reads pkItem and moves it on to the next one, or null after the last.
template <class TKEY, class TVAL>
static inline void GetNextMapItem(NiTMapBase<TKEY, TVAL>& kMap, NiTMapItem<TKEY, TVAL>*& pkItem, TKEY& key, TVAL& val) {
    NiTMapItem<TKEY, TVAL>* pkCurrent = pkItem;
    key = pkCurrent->m_key;
    val = pkCurrent->m_val;
    if (pkCurrent->m_pkNext) {
        pkItem = pkCurrent->m_pkNext;
        return;
    }
    unsigned int i = kMap.KeyToHashIndex(pkCurrent->m_key);
    for (i++; i < kMap.m_uiHashSize; i++) {
        NiTMapItem<TKEY, TVAL>* pkNext = kMap.m_ppkHashTable[i];
        if (pkNext) {
            pkItem = pkNext;
            return;
        }
    }
    pkItem = 0;
}

#endif // NI_TMAP_UTILITIES_H
