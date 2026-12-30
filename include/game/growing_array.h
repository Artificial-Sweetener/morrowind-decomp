// NetImmerse's NiTArray, which include/ni does not declare yet: an array that grows by
// itself. Working name.
#ifndef GAME_GROWING_ARRAY_H
#define GAME_GROWING_ARRAY_H

#include <mw/common.h>

template <class T> class GrowingArray {
public:
    virtual ~GrowingArray();

    void SetSize(unsigned int uiSize) {
        if (uiSize == m_uiMaxSize) return;
        if (uiSize < m_uiSize) {
            for (unsigned int i = uiSize; i < m_uiSize; i++) {
                if (m_pData[i]) {
                    m_pData[i] = 0;
                    m_uiFilled--;
                }
            }
            m_uiSize = uiSize;
        }
        T* pOld = m_pData;
        m_uiMaxSize = uiSize;
        m_pData = (T*)operator new(m_uiMaxSize * sizeof(T));
        for (unsigned int j = 0; j < m_uiSize; j++) m_pData[j] = pOld[j];
        operator delete(pOld);
    }

    void SetAt(unsigned int uiIndex, const T& rEntry) {
        if (uiIndex < m_uiMaxSize) {
            if (uiIndex >= m_uiSize) {
                m_uiSize = uiIndex + 1;
                if (rEntry) m_uiFilled++;
            } else {
                if (rEntry) {
                    if (!m_pData[uiIndex]) m_uiFilled++;
                } else {
                    if (m_pData[uiIndex]) m_uiFilled--;
                }
            }
            m_pData[uiIndex] = rEntry;
        }
    }

    unsigned int SetAtGrow(unsigned int uiIndex, const T& rEntry) {
        if (uiIndex >= m_uiMaxSize) SetSize(uiIndex + m_uiGrowBy);
        SetAt(uiIndex, rEntry);
        return uiIndex;
    }

    unsigned int Add(const T& rEntry) { return SetAtGrow(m_uiSize, rEntry); }

    T* m_pData;                   // +0x04
    unsigned int m_uiMaxSize;     // +0x08
    unsigned int m_uiSize;        // +0x0C: one more than the last index in use
    unsigned int m_uiFilled;      // +0x10: entries that are not null
    unsigned int m_uiGrowBy;      // +0x14
};
MW_ASSERT_SIZE(GrowingArray<char*>, 0x18);

#endif // GAME_GROWING_ARRAY_H
