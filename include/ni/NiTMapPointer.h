// The map which stores borrowed pointer keys and values.
#ifndef NI_TMAP_POINTER_H
#define NI_TMAP_POINTER_H

#include <ni/NiTMap.h>

template <>
inline NiTMapBase<void*, void*>::~NiTMapBase() {
    RemoveAll();
    delete[] m_ppkHashTable;
}

#endif // NI_TMAP_POINTER_H
