// NiTMapBase: NetImmerse's hash map template. Its virtuals hash and
// compare the keys and set and clear an item's key and value, so the
// string maps can copy their keys.
#ifndef NI_TMAP_H
#define NI_TMAP_H

template <class TKEY, class TVAL> class NiTMapItem {
public:
    TKEY m_key;                        // +0x00
    TVAL m_val;                        // +0x04
    NiTMapItem* m_pkNext;              // +0x08
};

template <class TKEY, class TVAL> class NiTMapBase {
public:
    typedef NiTMapItem<TKEY, TVAL> Item;

    explicit NiTMapBase(unsigned int uiHashSize);

    virtual ~NiTMapBase();                                    // 0x00
    virtual unsigned int KeyToHashIndex(TKEY key);            // 0x04
    virtual bool IsKeysEqual(TKEY key1, TKEY key2);           // 0x08
    virtual void SetValue(Item* pkItem, TKEY key, TVAL val);  // 0x0C
    virtual void ClearValue(Item* pkItem);                    // 0x10

    // A key already in the map has its value replaced.
    void SetAt(TKEY key, TVAL val) {
        unsigned int uiIndex = KeyToHashIndex(key);
        Item* pkItem;
        for (pkItem = m_ppkHashTable[uiIndex]; pkItem; pkItem = pkItem->m_pkNext) {
            if (IsKeysEqual(key, pkItem->m_key)) {
                ClearValue(pkItem);
                SetValue(pkItem, key, val);
                return;
            }
        }
        pkItem = new Item;
        SetValue(pkItem, key, val);
        pkItem->m_pkNext = m_ppkHashTable[uiIndex];
        m_ppkHashTable[uiIndex] = pkItem;
        m_uiCount++;
    }

    bool GetAt(TKEY key, TVAL& val) {
        unsigned int uiIndex = KeyToHashIndex(key);
        for (Item* pkItem = m_ppkHashTable[uiIndex]; pkItem; pkItem = pkItem->m_pkNext) {
            if (IsKeysEqual(key, pkItem->m_key)) {
                val = pkItem->m_val;
                return true;
            }
        }
        return false;
    }

    bool RemoveAt(TKEY key);

    void RemoveAll() {
        for (unsigned int i = 0; i < m_uiHashSize; i++) {
            while (m_ppkHashTable[i]) {
                Item* pkSave = m_ppkHashTable[i];
                m_ppkHashTable[i] = m_ppkHashTable[i]->m_pkNext;
                ClearValue(pkSave);
                delete pkSave;
            }
        }
        m_uiCount = 0;
    }

    unsigned int m_uiCount;            // +0x04
    unsigned int m_uiHashSize;         // +0x08
    Item** m_ppkHashTable;             // +0x0C

protected:
    NiTMapBase() {}
};

#endif // NI_TMAP_H
