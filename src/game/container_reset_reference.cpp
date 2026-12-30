// Moving a container's reference between its base record and its instance.
#include <game/container.h>
#include <game/data_handler.h>
#include <game/mesh_data.h>
#include <game/object_type.h>
#include <game/reference.h>

// The small helpers matter: with fewer of them VC6 inlines the last release of
// a model too. Working names.
static inline void SetModel(Actor* pActor, NiNode* pNode) { pActor->m_spSceneNode = pNode; }

static inline void ReleaseMesh(NiNode* pNode) {
    g_pDataHandler->m_pNonDynamicData->m_pMeshData->ReleaseMesh(pNode);
}

static inline void UpdateCollision(Actor* pActor) {
    pActor->AddToCollisionGroup(0);
    pActor->UpdateBoundingBox();
}

static inline bool IsInstanceOf(Actor* pActor, Actor* pBase) {
    return pActor->IsActorInstance() && pActor->GetBaseActor() == pBase;
}

static inline void AddUser(Actor* pActor) { pActor->m_iReferenceCount++; }

static inline int RemoveUser(Actor* pActor) { return --pActor->m_iReferenceCount; }

// The reference still shows the model of what it stood for before: an instance
// takes that model over, a base container drops it and shows its own.
void ResetReferenceToContainer(Actor* pContainer, Reference* pReference) {   // 0x00495690
    if (pContainer && pReference && pContainer->m_kObjectType.Get() == OBJECT_TYPE_CONTAINER) {
        Actor* pOld = (Actor*)pReference->m_pBaseObject;
        NiNode* pNode = pReference->m_spSceneNode;
        if (pNode && pOld && pOld != pContainer) {
            if (!IsInstanceOf(pContainer, pOld)) {
                if (pContainer == pOld->GetBaseActor()) {
                    AddUser(pContainer);
                    if (!pContainer->GetSceneGraphNode()) {
                        pContainer->LoadMesh();
                        UpdateCollision(pContainer);
                    }
                    SetModel(pOld, 0);
                    ReleaseMesh(pNode);
                }
            } else {
                SetModel(pContainer, pNode);
                UpdateCollision(pContainer);
                if (RemoveUser(pOld) == 0) {
                    NiNode* pModel = pOld->GetSceneGraphNode();
                    pOld->ReleaseModelAnimation();
                    ReleaseMesh(pModel);
                    SetModel(pOld, 0);
                }
            }
        }
    }
}
