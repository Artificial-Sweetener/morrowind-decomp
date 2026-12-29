// Actor::SetAIPackage.
#include <game/actor.h>

// Only an instance has a package, so the reference gets one if it has none.
void Actor::SetAIPackage(int iConfig, Reference* pReference) {   // 0x00497150
    Actor* pInstance = CreateInstance(pReference);
    if (pInstance) pInstance->SetAIPackage(iConfig, pReference);
}
