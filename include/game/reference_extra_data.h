// The extra data that ties a scene node to its reference (TES3ObjectExtraData).
// include/ni does not lay out NetImmerse's extra data yet. Working names.
#ifndef GAME_REFERENCE_EXTRA_DATA_H
#define GAME_REFERENCE_EXTRA_DATA_H

#include <ni/NiClasses.h>

class Reference;

struct ExtraDataRtti {
    const char* m_pcName;             // +0x00
    const NiRTTI* m_pBase;            // +0x04
};

class ReferenceExtraData {
public:
    virtual ~ReferenceExtraData();
    virtual const NiRTTI* GetRTTI() const;

    bool IsKindOf(const NiRTTI* pKind) const {
        for (const NiRTTI* p = GetRTTI(); p; p = ((const ExtraDataRtti*)p)->m_pBase) {
            if (p == pKind) return true;
        }
        return false;
    }

    Reference* GetReference() const { return m_pReference; }

    char m_pad04[0x0C];
    ReferenceExtraData* m_pNext;      // +0x10
    Reference* m_pReference;          // +0x14: only when it is a TES3ObjectExtraData
};

class ExtraDataOwner {
public:
    ReferenceExtraData* GetFirstExtraData();   // 0x004eee40 (folded)
};

// The first extra data of any scene object.
#define FIRST_EXTRA_DATA(pObject) (((ExtraDataOwner*)(pObject))->GetFirstExtraData())

static inline ReferenceExtraData* AsReferenceData(ReferenceExtraData* pData) {
    if (pData) return pData->IsKindOf(&TES3ObjectExtraData::m_RTTI) ? pData : 0;
    return 0;
}

#endif // GAME_REFERENCE_EXTRA_DATA_H
