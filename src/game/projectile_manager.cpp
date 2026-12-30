// The projectile manager: steps, saves, loads and clears the active projectiles.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile_active.h>
#include <game/node_transform.h>
#include <game/object.h>
#include <game/projectile_manager.h>
#include <game/reference.h>
#include <game/tes3_file.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

extern unsigned char g_bUpdatingProjectiles;   // 0x007d1870: working name

static inline void RemoveProjectileNode(ProjectileManager* pManager, IteratedList::Node* pNode) {
    pManager->m_kCriticalSection.Enter("ProjectileManager::RemoveProjectile");
    pManager->m_kActiveProjectiles.RemoveNode(pNode);
    pManager->m_kCriticalSection.Leave();
}

ProjectileManager::ProjectileManager() {
}

// A projectile whose node is still a collider is left alone.
static __forceinline void ClearList(ProjectileManager* pManager) {
    pManager->m_kCriticalSection.Enter("ProjectileManager::ClearProjectileList");
    for (IteratedList::Node* p = pManager->m_kActiveProjectiles.GetFirst(); p; p = pManager->m_kActiveProjectiles.GetNext()) {
        MobileProjectile* pProjectile = (MobileProjectile*)p->m_pData;
        if (pProjectile && p) {
            Reference* pReference = pProjectile->m_pReference;
            g_pWorldController->m_pMobManager->RemoveMob(pReference);
            Reference* pStillThere = pProjectile->m_pReference;
            if (!g_pWorldController->m_pMobManager->ContainsCollider(pStillThere->m_spSceneNode)) {
                delete pProjectile;
                RemoveProjectileNode(pManager, p);
            }
        }
    }
    pManager->m_kCriticalSection.Leave();
}

void ProjectileManager::ClearProjectileList() {
    ClearList(this);
}

ProjectileManager::~ProjectileManager() {
    ClearList(this);
}

void ProjectileManager::DisableProjectile(MobileProjectile* pProjectile) {
    m_kCriticalSection.Enter("ProjectileManager::DisableProjectile");
    if (m_kActiveProjectiles.FindData(pProjectile)) pProjectile->EnterLeaveSimulation(false);
    m_kCriticalSection.Leave();
}

void ProjectileManager::CalculateMovement() {
    m_kCriticalSection.Enter("ProjectileManager::CalculateMovement");
    for (IteratedList::Node* p = m_kActiveProjectiles.GetFirst(); p; p = m_kActiveProjectiles.GetNext()) {
        MobileProjectile* pProjectile = (MobileProjectile*)p->m_pData;
        if (pProjectile) {
            float fDeltaTime = g_pWorldController->m_fDeltaTime;
            pProjectile->ProcessMovement(fDeltaTime);
        }
    }
    m_kCriticalSection.Leave();
}

void ProjectileManager::ResolveCollisions(float fDeltaTime) {
    m_kCriticalSection.Enter("ProjectileManager::ResolveCollisions");
    for (IteratedList::Node* p = m_kActiveProjectiles.GetFirst(); p; p = m_kActiveProjectiles.GetNext()) {
        MobileProjectile* pProjectile = (MobileProjectile*)p->m_pData;
        if (pProjectile) {
            IteratedList::Node* pCursor = m_kActiveProjectiles.m_pCursor;
            pProjectile->GatherCollisions(fDeltaTime);
            pProjectile->ResolveCollisions();
            m_kActiveProjectiles.m_pCursor = pCursor;
        }
    }
    m_kCriticalSection.Leave();
}

void ProjectileManager::SaveProjectiles(TES3File* pFile) {
    m_kCriticalSection.Enter("ProjectileManager::SaveProj");
    if (!m_kActiveProjectiles.m_uiCount) {
        m_kCriticalSection.Leave();
        return;
    }
    BaseObject kRecord;
    kRecord.m_kObjectType.Set('JORP');
    kRecord.WriteFileHeader(pFile);
    for (IteratedList::Node* p = m_kActiveProjectiles.GetFirst(); p; p = m_kActiveProjectiles.GetNext()) {
        char acData[0xB8];
        ((MobileProjectile*)p->m_pData)->SerializeExtraData(acData);
        pFile->WriteChunkData('MANP', acData, sizeof(acData));
    }
    m_kCriticalSection.Leave();
    pFile->EndRecord();
}

// Until InitProjectiles the list holds the records themselves.
void ProjectileManager::LoadProjectiles(TES3File* pFile) {
    if (pFile->GetFirstSubrecord() != 'JORP') return;
    m_kCriticalSection.Enter("ProjectileManager::LoadProj");
    if (m_kActiveProjectiles.m_uiCount) {
        ClearList(this);
        m_kActiveProjectiles.RemoveAll();
        m_kActiveProjectiles.Clear();
    }
    for (unsigned int uiType = pFile->GetNextSubrecord(); uiType; uiType = pFile->GetNextSubrecord()) {
        if (uiType == 'MANP') {
            ProjectileSaveData* pData = (ProjectileSaveData*)::operator new(sizeof(ProjectileSaveData));
            pFile->ReadChunkData(pData, sizeof(ProjectileSaveData));
            m_kActiveProjectiles.AddTail(pData);
        }
        if (!pFile->HasNextSubrecord()) break;
    }
    m_kCriticalSection.Leave();
}

// Makes projectiles of the records, once their objects and actors are loaded. A spell's
// projectile goes back to its cast; without the cast it is dropped.
void ProjectileManager::InitProjectiles(NonDynamicData* pData) {
    m_kCriticalSection.Enter("ProjectileManager::InitProj");
    for (IteratedList::Node* pNode = m_kActiveProjectiles.GetFirst(); pNode; pNode = m_kActiveProjectiles.GetNext()) {
        ProjectileSaveData* pRecord = (ProjectileSaveData*)pNode->m_pData;
        if (!pRecord) continue;
        MobileActor* pFiringActor = 0;
        BaseObject* pActor = pData->ResolveObject(pRecord->m_szFiringActorID);
        if (pActor && pActor->IsActorInstance()) {
            Reference* pActorReference = (Reference*)((Object*)pActor)->m_pReferenceToThis;
            if (pActorReference) pFiringActor = (MobileActor*)pActorReference->GetAttachedMobileObject();
        }
        Object* pObject = (Object*)pData->ResolveObject(pRecord->m_szObjectID);
        if (pObject) {
            NiPoint3 kOrientation = NiPoint3::ZERO;
            Reference* pReference = pData->CreateReference(pObject, &pRecord->m_kPosition, &kOrientation);
            MobileProjectile* pProjectile = 0;
            if (pRecord->m_uiSpellInstanceSerial) {
                MagicSourceInstance* pInstance =
                    g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(pRecord->m_uiSpellInstanceSerial);
                if (pInstance) {
                    MobileSpellProjectile* pSpell =
                        new MobileSpellProjectile(pReference, pFiringActor, pRecord->m_uiSpellInstanceSerial);
                    pInstance->m_pMagicProjectile = pSpell;
                    pSpell->SetRotationSpeed(pRecord->m_fRotationSpeed);
                    pProjectile = pSpell;
                }
            } else {
                pProjectile = new MobileProjectile(pReference, pFiringActor);
            }
            if (pProjectile) {
                pProjectile->m_fDamage = pRecord->m_fDamage;
                pProjectile->m_fAttackSwing = pRecord->m_fAttackSwing;
                pProjectile->m_fInitialSpeed = pRecord->m_fInitialSpeed;
                pProjectile->m_fUnknown94 = pRecord->m_fUnknown08;
                pProjectile->m_fAnimTime = pRecord->m_fAnimTime;
                *(NiPoint3*)pProjectile->m_afVelocity = pRecord->m_kVelocity;
                if (pRecord->m_szFiringWeaponID[0]) {
                    pProjectile->m_pFiringWeapon =
                        (Weapon*)g_pDataHandler->m_pNonDynamicData->ResolveObject(pRecord->m_szFiringWeaponID);
                } else {
                    pProjectile->m_pFiringWeapon = 0;
                }
                pProjectile->SetActorFlag8(true);
                pProjectile->m_usMovementFlags |= 0x200F;
                g_pWorldController->m_pMobManager->AddMob(pProjectile->m_pReference);
                pProjectile->SetupCollision();
                pProjectile->EnterLeaveSimulation(true);
                NiNode* pSceneNode = pReference->m_spSceneNode;
                NODE_TRANSFORM(pSceneNode)->SetLocalRotation(pRecord->m_kRotation);
                m_pRootNode->AttachChild(pSceneNode, true);
                delete pRecord;
                pNode->m_pData = pProjectile;
            } else {
                delete pRecord;
                m_kActiveProjectiles.RemoveNode(pNode);
            }
        } else {
            ReportWarning("Unable to locate Base Object '%s' in Projectile Init.\r\n", pRecord->m_szObjectID);
            delete pRecord;
            m_kActiveProjectiles.RemoveNode(pNode);
        }
    }
    m_kCriticalSection.Leave();
    m_pRootNode->UpdateProperties();
    m_pRootNode->Update(0.0f, false, true);
}

MobileProjectile* ProjectileManager::CreateProjectile(Object* pObject, MobileActor* pFiringActor) {
    NiPoint3 kPosition = NiPoint3::ZERO;
    NiPoint3 kOrientation = NiPoint3::ZERO;
    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    Reference* pReference = pData->CreateReference(pObject, &kPosition, &kOrientation);
    return new MobileProjectile(pReference, pFiringActor);
}

static inline void AddProjectileNode(ProjectileManager* pManager, MobileProjectile* pProjectile) {
    pManager->m_kCriticalSection.Enter("ProjectileManager::AddSpellProjectile");
    pManager->m_kActiveProjectiles.AddTail(pProjectile);
    pManager->m_kCriticalSection.Leave();
}

MobileSpellProjectile* ProjectileManager::AddSpellProjectile(Object* pObject, MobileActor* pFiringActor, unsigned int uiSerial) {
    NiPoint3 kPosition = NiPoint3::ZERO;
    if (g_pDataHandler->GetCurrentCell()->IsInterior() && pFiringActor) kPosition = *pFiringActor->GetReferencePosition();
    NiPoint3 kOrientation = NiPoint3::ZERO;
    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    Reference* pReference = pData->CreateReference(pObject, &kPosition, &kOrientation);
    MobileSpellProjectile* pProjectile = new MobileSpellProjectile(pReference, pFiringActor, uiSerial);
    g_pWorldController->m_pMobManager->AddMob(pProjectile->m_pReference);
    AddProjectileNode(this, pProjectile);
    return pProjectile;
}

void ProjectileManager::Update() {
    g_bUpdatingProjectiles = true;
    m_kCriticalSection.Enter("ProjectileManager::Update");
    for (IteratedList::Node* p = m_kActiveProjectiles.GetFirst(); p; p = m_kActiveProjectiles.GetNext()) {
        MobileProjectile* pProjectile = (MobileProjectile*)p->m_pData;
        if (pProjectile) {
            if (IsActive(pProjectile)) pProjectile->UpdateVisuals();
            if (pProjectile->m_ucFlagExpire && p) {
                g_pWorldController->m_pMobManager->RemoveMob(pProjectile->m_pReference);
                if (!g_pWorldController->m_pMobManager->ContainsCollider(pProjectile->m_pReference->m_spSceneNode)) {
                    delete pProjectile;
                    RemoveProjectileNode(this, p);
                }
            }
        }
    }
    m_kCriticalSection.Leave();
    g_bUpdatingProjectiles = false;
}
