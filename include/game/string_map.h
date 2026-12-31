// A NetImmerse hash map whose keys are strings: compared without case and
// copied in (ObjectIdMap's functions serve every value type). Working names.
#ifndef GAME_STRING_MAP_H
#define GAME_STRING_MAP_H

#include <ni/NiTMapUtilities.h>

template <class TVAL> class StringMap : public NiTMapBase<const char*, TVAL> {
public:
    StringMap(unsigned int uiHashSize) : NiTMapBase<const char*, TVAL>(uiHashSize) {}
    virtual ~StringMap();
    virtual unsigned int KeyToHashIndex(const char* pcKey);
    virtual bool IsKeysEqual(const char* pcKey1, const char* pcKey2);
    virtual void SetValue(NiTMapItem<const char*, TVAL>* pkItem, const char* pcKey, TVAL val);
    virtual void ClearValue(NiTMapItem<const char*, TVAL>* pkItem);
};

#endif // GAME_STRING_MAP_H
