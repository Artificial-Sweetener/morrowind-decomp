// Whether a reference passes one of the detection filters. Function names are
// working names.
#include <game/actor.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/reference.h>

static inline MobileActor* UI_MobileActorOf(Reference* pReference) {
    return (MobileActor*)pReference->GetAttachedMobileObject();
}

static inline Inventory* UI_DetectInventory(Reference* pReference) {
    Actor* pActor;
    if ((pReference->m_pBaseObject->m_kObjectType.Get() == 'AERC'
            || pReference->m_pBaseObject->m_kObjectType.Get() == '_CPN')
        && UI_MobileActorOf(pReference)) {
        pActor = UI_MobileActorOf(pReference)->GetActorBase();
    } else if (pReference->m_pBaseObject->m_kObjectType.Get() == 'TNOC') {
        pActor = (Actor*)pReference->m_pBaseObject;
    } else {
        return 0;
    }
    return pActor->GetInventory();
}

bool __cdecl UI_ReferenceMatchesDetect(Reference* pReference, int iFilter) {   // 0x005ecff0
    bool bMatch = false;
    if (pReference->GetDisabled() || pReference->GetDeleted()) return false;
    switch (iFilter) {
    case 'HCNE':
        bMatch = ((Object*)pReference->m_pBaseObject)->GetEnchantment() != 0;
        if (!bMatch) {
            Inventory* pInventory = UI_DetectInventory(pReference);
            if (pInventory) bMatch = pInventory->GetFlagBit(1);
        }
        break;
    case 'KCOL':
        bMatch = pReference->IsKeyReference();
        if (!bMatch) {
            Inventory* pInventory = UI_DetectInventory(pReference);
            if (pInventory) bMatch = pInventory->GetFlagBit(2);
        }
        break;
    case 'AERC':
    case '_CPN':
        bMatch = pReference->m_pBaseObject->m_kObjectType.Get() == iFilter;
        if (bMatch && UI_MobileActorOf(pReference)) {
            if (UI_MobileActorOf(pReference)->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD) bMatch = false;
        }
        break;
    }
    return bMatch;
}
