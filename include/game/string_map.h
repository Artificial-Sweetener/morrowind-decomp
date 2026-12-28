// A NetImmerse hash map whose keys are strings: compared without case and
// copied in (ObjectIdMap's functions serve every value type). Working names.
#ifndef GAME_STRING_MAP_H
#define GAME_STRING_MAP_H

#include <string.h>
#include <ni/NiTMap.h>

// The part of NiTMapBase that ni/NiTMap.h does not declare yet: making a map
// and going through it.
template <class TKEY, class TVAL> class GameMapBase : public NiTMapBase<TKEY, TVAL> {
public:
    GameMapBase(unsigned int uiHashSize) {
        m_uiHashSize = uiHashSize;
        m_uiCount = 0;
        m_ppkHashTable = new NiTMapItem<TKEY, TVAL>*[m_uiHashSize];
        memset(m_ppkHashTable, 0, m_uiHashSize * sizeof(NiTMapItem<TKEY, TVAL>*));
    }

    unsigned int GetCount() const { return m_uiCount; }

    // The first item, or null when the map is empty.
    NiTMapItem<TKEY, TVAL>* GetFirstItem() const {
        for (unsigned int i = 0; i < m_uiHashSize; i++) {
            if (m_ppkHashTable[i]) return m_ppkHashTable[i];
        }
        return 0;
    }

    // Reads pkItem and moves it on to the next one, or null after the last.
    void GetNextItem(NiTMapItem<TKEY, TVAL>*& pkItem, TKEY& key, TVAL& val) {
        NiTMapItem<TKEY, TVAL>* pkCurrent = pkItem;
        key = pkCurrent->m_key;
        val = pkCurrent->m_val;
        if (pkCurrent->m_pkNext) {
            pkItem = pkCurrent->m_pkNext;
            return;
        }
        unsigned int i = KeyToHashIndex(pkCurrent->m_key);
        for (i++; i < m_uiHashSize; i++) {
            NiTMapItem<TKEY, TVAL>* pkNext = m_ppkHashTable[i];
            if (pkNext) {
                pkItem = pkNext;
                return;
            }
        }
        pkItem = 0;
    }
};

template <class TVAL> class StringMap : public GameMapBase<const char*, TVAL> {
public:
    StringMap(unsigned int uiHashSize) : GameMapBase<const char*, TVAL>(uiHashSize) {}
    virtual ~StringMap();
    virtual unsigned int KeyToHashIndex(const char* pcKey);
    virtual bool IsKeysEqual(const char* pcKey1, const char* pcKey2);
    virtual void SetValue(NiTMapItem<const char*, TVAL>* pkItem, const char* pcKey, TVAL val);
    virtual void ClearValue(NiTMapItem<const char*, TVAL>* pkItem);
};

#endif // GAME_STRING_MAP_H
