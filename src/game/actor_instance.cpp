// Giving a placed actor an instance of its own.
#include <string.h>
#include <game/cell.h>
#include <game/creature.h>
#include <game/data_handler.h>
#include <game/npc.h>
#include <game/reference.h>

static inline void RegisterInstance(Actor* pInstance, Reference* pReference) {
    pReference->m_pBaseObject = pInstance;
    g_pDataHandler->m_pNonDynamicData->m_pObjects->PushBack((Reference*)pInstance);
    ObjectMapContainer* pObjectsById = g_pDataHandler->m_pNonDynamicData->m_pAllObjectsById;
    pObjectsById->Add(pInstance->GetObjectID(), pInstance);
    pInstance->SetObjectModified(true);
    pReference->SetObjectModified(true);
}

// VC6 merges the two copies of the last steps, but they have to stand in both
// branches: with one copy after them the creature branch does not match.
Actor* Actor::CreateInstance(Reference* pReference) {   // 0x00496ff0
    Actor* pInstance = 0;
    if (GetCloneShared() && pReference) {
        if (pReference->m_pBaseObject->m_kObjectType.Get() == '_CPN') {
            pInstance = new NPCInstance((NPC*)this, pReference);
            if (!_stricmp(Actor::GetObjectID(), "Player")) {
                SetObjectModified(true);
                pInstance->SetID("PlayerSaveGame");
            } else if (!_stricmp(Actor::GetObjectID(), "Player1stPerson")) {
                pInstance->SetID("Player1stPerson");
            }
            m_iCloneCount++;
            RegisterInstance(pInstance, pReference);
        } else {
            pInstance = new CreatureInstance((Creature*)this, pReference);
            m_iCloneCount++;
            RegisterInstance(pInstance, pReference);
        }
    }
    return pInstance;
}
