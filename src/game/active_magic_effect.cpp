// The active magic effects on a mobile actor (MWSE: MACTActiveEffects).
#include <list>
#include <game/mobile.h>

typedef std::list<ActiveMagicEffect> StdEffectList;

// The list is a std::list underneath, emptied once here and once more by its
// own destructor.
ActiveMagicEffectList::~ActiveMagicEffectList() {   // 0x0055c930
    StdEffectList& rkList = (StdEffectList&)*this;
    rkList.clear();
    rkList.~StdEffectList();
}

bool ActiveMagicEffectList::RemoveBySerial(unsigned int uiSerial, unsigned char ucEffectIndex) {
    if (m_uiCount) {
        for (ActiveMagicEffectNode* p = m_pHead->m_pNext; p != m_pHead; p = p->m_pNext) {
            if (p->m_kData.m_uiMagicInstanceSerial == uiSerial && p->m_kData.m_ucMagicInstanceEffectIndex == ucEffectIndex) {
                p->m_pPrev->m_pNext = p->m_pNext;
                p->m_pNext->m_pPrev = p->m_pPrev;
                delete p;
                m_uiCount--;
                return true;
            }
        }
    }
    return false;
}

ActiveMagicEffectIterator ActiveMagicEffectList::FindBySerial(unsigned int uiSerial, unsigned char ucEffectIndex) {
    if (!m_uiCount) return end();
    for (ActiveMagicEffectNode* pNode = m_pHead->m_pNext; pNode != m_pHead; pNode = pNode->m_pNext) {
        if (pNode->m_kData.m_uiMagicInstanceSerial == uiSerial && pNode->m_kData.m_ucMagicInstanceEffectIndex == ucEffectIndex) return pNode;
    }
    return end();
}
