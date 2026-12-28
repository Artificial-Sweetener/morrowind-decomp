// What the scene node of a mobile object calls for everything it runs into.
#include <game/bounding_volume.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/node_cast.h>
#include <game/node_transform.h>
#include <game/node_velocity.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/reference_extra_data.h>
#include <ni/NiClasses.h>
#include <ni/NiNode.h>

#define COLLIDE_HANDLED 0
#define COLLIDE_IGNORED 1   // the mobile does not take part in collisions now

static inline NiPoint3 Scale(const NiPoint3& kPoint, float f) { return NiPoint3(kPoint.x * f, kPoint.y * f, kPoint.z * f); }

static inline NiPoint3 Add(const NiPoint3& kA, const NiPoint3& kB) { return NiPoint3(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z); }

static inline int GetObjectType(BaseObject* pObject) { return pObject->m_kObjectType.Get(); }

static inline NiBoundingVolume* GetWorldVolume(MobileObject* pMobile) {
    return ((NodeCollision*)(NiNode*)pMobile->GetReference()->m_spSceneNode)->m_pWorldVolume;
}

static inline bool IsAvoidNode(NiNode* pNode) {
    for (const NiRTTI* pRTTI = pNode->GetRTTI(); pRTTI; pRTTI = ((const NodeCastRtti*)pRTTI)->m_pBase) {
        if (pRTTI == &AvoidNode::m_RTTI) return true;
    }
    return false;
}

// For everything that has no type of collision of its own.
static inline void SetObjectCollision(Collision& kCollision, bool bAvoid) {
    unsigned char& ucType = kCollision.m_ucCollisionType;
    if (bAvoid) ucType = COLLISION_TYPE_AVOID;
    else ucType = COLLISION_TYPE_OBJECT;
}

// Turns a hit into a Collision. What was hit is looked up through the extra data
// that ties a node to its reference, first on the collidee and then on the nodes
// above it. Weapons and ammunition don't stop an actor.
int CollideMobileActor(NodeCollideRecord* pRecord) {   // 0x0055ef30
    NiNode* pCollider = pRecord->m_pCollider;
    MobileObject* pMobile = (MobileObject*)((NodeCollision*)pCollider)->m_pCollideUserData;
    if (!IsActive(pMobile) || !pMobile->GetActorBit(MOBILE_BIT_COLLISION_ACTIVE)) return COLLIDE_IGNORED;
    Collision kCollision;
    kCollision.m_bValid = true;
    kCollision.m_ucCollisionType = COLLISION_TYPE_OBJECT;
    kCollision.m_fTime = pRecord->m_fTime;
    kCollision.m_kPoint = pRecord->m_kPoint;
    kCollision.m_kObjectPosition = Add(NODE_TRANSFORM(pCollider)->m_kWorldPosition, Scale(GetNodeVelocity(pCollider), pRecord->m_fTime));
    kCollision.m_kVelocity = GetNodeVelocity(pCollider);
    kCollision.m_kNormal.Pack(pRecord->m_kNormal);
    kCollision.m_spColliderRoot = pRecord->m_pCollidee;
    kCollision.m_pColliderRef = 0;
    kCollision.m_ucProcessingState = GetWorldVolume(pMobile)->GetHitPart();
    NiNode* pShapeParent = NODE_TRANSFORM(pRecord->m_pShape)->GetParent();
    bool bAvoid = pShapeParent && IsAvoidNode(pShapeParent);
    for (ReferenceExtraData* pData = FIRST_EXTRA_DATA(pRecord->m_pCollidee); pData; pData = pData->m_pNext) {
        ReferenceExtraData* pReferenceData = AsReferenceData(pData);
        if (pReferenceData) {
            Reference* pReference = pReferenceData->GetReference();
            switch (GetObjectType(pReference->m_pBaseObject)) {
            case OBJECT_TYPE_ACTIVATOR:
            case OBJECT_TYPE_CONTAINER_CLONE:
            case OBJECT_TYPE_DOOR:
                kCollision.m_ucCollisionType = bAvoid ? COLLISION_TYPE_AVOID : COLLISION_TYPE_ACTIVATOR;
                break;
            case OBJECT_TYPE_AMMO:
            case OBJECT_TYPE_WEAPON:
                if (pMobile->IsActor()) return COLLIDE_HANDLED;
                kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                break;
            case OBJECT_TYPE_CREATURE:
            case OBJECT_TYPE_NPC:
                kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                break;
            default:
                SetObjectCollision(kCollision, bAvoid);
                break;
            }
            kCollision.m_pColliderRef = pReference;
            break;
        }
        kCollision.m_pColliderRef = 0;
        SetObjectCollision(kCollision, bAvoid);
    }
    if (!kCollision.m_pColliderRef) {
        bool bFound = false;
        for (NiNode* pParent = NODE_TRANSFORM(pRecord->m_pCollidee)->GetParent(); pParent && !bFound; pParent = NODE_TRANSFORM(pParent)->GetParent()) {
            for (ReferenceExtraData* pData = FIRST_EXTRA_DATA(pParent); pData; pData = pData->m_pNext) {
                ReferenceExtraData* pReferenceData = AsReferenceData(pData);
                if (pReferenceData) {
                    Reference* pReference = pReferenceData->GetReference();
                    switch (GetObjectType(pReference->m_pBaseObject)) {
                    case OBJECT_TYPE_ACTIVATOR:
                    case OBJECT_TYPE_CONTAINER_CLONE:
                    case OBJECT_TYPE_DOOR:
                        kCollision.m_ucCollisionType = bAvoid ? COLLISION_TYPE_AVOID : COLLISION_TYPE_ACTIVATOR;
                        break;
                    case OBJECT_TYPE_AMMO:
                    case OBJECT_TYPE_WEAPON:
                        if (pMobile->IsActor()) return COLLIDE_HANDLED;
                        kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                        break;
                    case OBJECT_TYPE_CREATURE:
                    case OBJECT_TYPE_NPC:
                        kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                        break;
                    default:
                        SetObjectCollision(kCollision, bAvoid);
                        break;
                    }
                    kCollision.m_pColliderRef = pReference;
                    bFound = true;
                }
            }
        }
    }
    pMobile->HandleCollision(&kCollision);
    return COLLIDE_HANDLED;
}

// The same for mobiles that are not actors. They have one volume only, and an
// AvoidNode makes no difference for a door found above the collidee.
int CollideMobileObject(NodeCollideRecord* pRecord) {   // 0x0055f300
    NiNode* pCollider = pRecord->m_pCollider;
    MobileObject* pMobile = (MobileObject*)((NodeCollision*)pCollider)->m_pCollideUserData;
    if (!IsActive(pMobile) || !pMobile->GetActorBit(MOBILE_BIT_COLLISION_ACTIVE)) return COLLIDE_IGNORED;
    Collision kCollision;
    kCollision.m_bValid = true;
    kCollision.m_ucCollisionType = COLLISION_TYPE_OBJECT;
    kCollision.m_fTime = pRecord->m_fTime;
    kCollision.m_kPoint = pRecord->m_kPoint;
    kCollision.m_kObjectPosition = Add(NODE_TRANSFORM(pCollider)->m_kWorldPosition, Scale(GetNodeVelocity(pCollider), pRecord->m_fTime));
    kCollision.m_kVelocity = GetNodeVelocity(pCollider);
    kCollision.m_kNormal.Pack(pRecord->m_kNormal);
    kCollision.m_spColliderRoot = pRecord->m_pCollidee;
    kCollision.m_pColliderRef = 0;
    kCollision.m_ucProcessingState = 1;
    NiNode* pShapeParent = NODE_TRANSFORM(pRecord->m_pShape)->GetParent();
    bool bAvoid = pShapeParent && IsAvoidNode(pShapeParent);
    for (ReferenceExtraData* pData = FIRST_EXTRA_DATA(pRecord->m_pCollidee); pData; pData = pData->m_pNext) {
        ReferenceExtraData* pReferenceData = AsReferenceData(pData);
        if (pReferenceData) {
            Reference* pReference = pReferenceData->GetReference();
            switch (GetObjectType(pReference->m_pBaseObject)) {
            case OBJECT_TYPE_ACTIVATOR:
            case OBJECT_TYPE_CONTAINER_CLONE:
            case OBJECT_TYPE_DOOR:
                kCollision.m_ucCollisionType = bAvoid ? COLLISION_TYPE_AVOID : COLLISION_TYPE_ACTIVATOR;
                break;
            case OBJECT_TYPE_AMMO:
            case OBJECT_TYPE_WEAPON:
                if (pMobile->IsActor()) return COLLIDE_HANDLED;
                kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                break;
            case OBJECT_TYPE_CREATURE:
            case OBJECT_TYPE_NPC:
                kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                break;
            default:
                SetObjectCollision(kCollision, bAvoid);
                break;
            }
            kCollision.m_pColliderRef = pReference;
            break;
        }
        kCollision.m_pColliderRef = 0;
        SetObjectCollision(kCollision, bAvoid);
    }
    if (!kCollision.m_pColliderRef) {
        bool bFound = false;
        for (NiNode* pParent = NODE_TRANSFORM(pRecord->m_pCollidee)->GetParent(); pParent && !bFound; pParent = NODE_TRANSFORM(pParent)->GetParent()) {
            for (ReferenceExtraData* pData = FIRST_EXTRA_DATA(pParent); pData; pData = pData->m_pNext) {
                ReferenceExtraData* pReferenceData = AsReferenceData(pData);
                if (pReferenceData) {
                    Reference* pReference = pReferenceData->GetReference();
                    switch (GetObjectType(pReference->m_pBaseObject)) {
                    case OBJECT_TYPE_ACTIVATOR:
                    case OBJECT_TYPE_CONTAINER_CLONE:
                    case OBJECT_TYPE_DOOR:
                        kCollision.m_ucCollisionType = COLLISION_TYPE_ACTIVATOR;
                        break;
                    case OBJECT_TYPE_AMMO:
                    case OBJECT_TYPE_WEAPON:
                        if (pMobile->IsActor()) return COLLIDE_HANDLED;
                        kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                        break;
                    case OBJECT_TYPE_CREATURE:
                    case OBJECT_TYPE_NPC:
                        kCollision.m_ucCollisionType = COLLISION_TYPE_ACTOR;
                        break;
                    default:
                        SetObjectCollision(kCollision, bAvoid);
                        break;
                    }
                    kCollision.m_pColliderRef = pReference;
                    bFound = true;
                }
            }
        }
    }
    pMobile->HandleCollision(&kCollision);
    return COLLIDE_HANDLED;
}
