// MagicEffect::GetDescription, and attaching body parts to a reference. Class
// and member names are working names unless a header already has the class.
#include <game/data_handler.h>
#include <game/magic_effect.h>
#include <game/object_type.h>
#include <ni/NiRefObject.h>

const char* MagicEffect::GetDescription() {   // 0x004a9780
    if (!g_pDataHandler->m_pNonDynamicData->m_bIsModifyingMasters) ReadDescription();
    return m_pcDescription;
}

struct ObjectTag {
    int Get();                                  // 0x004ee8b0
};
struct ContainerObject {
    int m_iField0;
    ObjectTag m_kTag;                           // +0x04
    void* FindActor();                          // 0x004e50c0
};

class ReferenceHolder {
public:
    bool Attach();                              // 0x004d9dd0
    void AttachReference(ContainerObject* pObject);   // 0x004d9e10
    char m_pad00[0x18];
    ContainerObject* m_pObject;                 // +0x18
};

bool ReferenceHolder::Attach() {
    ContainerObject* pObject = m_pObject;
    if (pObject) {
        if (pObject->m_kTag.Get() == OBJECT_TYPE_REFERENCE && pObject->FindActor()) AttachReference(pObject);
        return true;
    }
    return false;
}
