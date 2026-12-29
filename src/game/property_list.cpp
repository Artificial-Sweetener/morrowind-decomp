// PropertyList: changing its first entry and removing them all.
#include <game/node_properties.h>

void PropertyList::Set(NiPointer<NiProperty> spProperty) {   // 0x00430ef0
    if (!spProperty) return;
    m_spProperty = spProperty.m_pObject;
}

void PropertyList::RemoveAll() {   // 0x004534c0
    if (m_pNext) {
        do {
            PropertyList* pNext = m_pNext->m_pNext;
            delete m_pNext;
            m_pNext = pNext;
        } while (m_pNext);
    }
    m_spProperty = 0;
}
