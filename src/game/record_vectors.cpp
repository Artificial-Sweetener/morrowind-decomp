// std::vector helpers for the 0x24-byte records and 0x10-byte containers.
// The names are working names. Copy construction and destruction remain
// out of line, and std::_Construct is called rather than inlined.
#include <vector>
#include <mw/common.h>
#include <ni/NiRefObject.h>

struct RecordValues : std::vector<unsigned int> {
    // VC6 must evaluate the source size before the destination capacity.
    __forceinline bool FitsIn(const RecordValues& kDestination) const {
        const size_type uiSourceSize = size();
        return uiSourceSize <= kDestination.capacity();
    }

    RecordValues& operator=(const RecordValues& kSource) {
        if (this == &kSource) {
            return *this;
        }
        if (kSource.size() <= size()) {
            iterator pCopied = std::copy(kSource.begin(), kSource.end(), _First);
            _Destroy(pCopied, _Last);
            _Last = _First + kSource.size();
        } else if (kSource.FitsIn(*this)) {
            const_iterator pTail = kSource.begin() + size();
            std::copy(kSource.begin(), pTail, _First);
            _Ucopy(pTail, kSource.end(), _Last);
            _Last = _First + kSource.size();
        } else {
            _Destroy(_First, _Last);
            allocator.deallocate(_First, _End - _First);
            _First = allocator.allocate(kSource.size(), 0);
            _Last = _Ucopy(kSource.begin(), kSource.end(), _First);
            _End = _Last;
        }
        return *this;
    }
};

struct Record36 {
    NiPointer<NiRefObject> m_spFirst;
    NiPointer<NiRefObject> m_spSecond;
    unsigned int m_ui08;
    unsigned int m_ui0C;
    unsigned int m_ui10;
    RecordValues m_kValues;
    Record36();
    Record36(const Record36&);
    Record36& operator=(const Record36&);
    ~Record36();
};

MW_ASSERT_SIZE(Record36, 0x24);
MW_ASSERT_OFFSET(Record36, m_kValues, 0x14);

struct Record16 {
    char m_data[0x10];
    Record16();
    Record16(const Record16&);
    Record16& operator=(const Record16&);
    ~Record16();
};

bool operator<(const Record36&, const Record36&);
bool operator==(const Record36&, const Record36&);
bool operator<(const Record16&, const Record16&);
bool operator==(const Record16&, const Record16&);

namespace std {
void __cdecl _Construct(Record36* p, const Record36& v);
void __cdecl _Construct(Record16* p, const Record16& v);
}

template class std::vector<Record36>;
template class std::vector<Record16>;

// Fill and copy ranges of whole Record36 vectors.
typedef std::vector<Record36> Record36Vector;
namespace std {
template Record36Vector* __cdecl copy(Record36Vector*, Record36Vector*, Record36Vector*);
template void __cdecl fill(Record36Vector*, Record36Vector*, const Record36Vector&);
template Record36Vector* __cdecl copy_backward(Record36Vector*, Record36Vector*, Record36Vector*);
}

static inline void AssignReference(NiPointer<NiRefObject>& kTarget, const NiPointer<NiRefObject>& kSource) {
    if (kTarget.m_pObject != kSource.m_pObject) {
        if (kTarget.m_pObject) kTarget.m_pObject->DecRefCount();
        kTarget.m_pObject = kSource.m_pObject;
        if (kTarget.m_pObject) kTarget.m_pObject->IncRefCount();
    }
}

inline Record36& Record36::operator=(const Record36& kOther) {
    AssignReference(m_spFirst, kOther.m_spFirst);
    AssignReference(m_spSecond, kOther.m_spSecond);
    m_ui08 = kOther.m_ui08;
    m_ui0C = kOther.m_ui0C;
    m_ui10 = kOther.m_ui10;
    m_kValues = kOther.m_kValues;
    return *this;
}

namespace std {
template void __cdecl fill(Record36*, Record36*, const Record36&);
}
