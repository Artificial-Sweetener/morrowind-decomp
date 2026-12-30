// What the SetupCollision functions of the mobiles share: the box around a
// model, the node that carries it and what the node calls. Working names.
#ifndef GAME_COLLISION_BOX_SETUP_H
#define GAME_COLLISION_BOX_SETUP_H

#include <game/bounding_volume.h>
#include <game/reference.h>
#include <game/unit_axes.h>
#include <ni/NiNode.h>

void ShowBoundingBox(NiNode* pNode, bool bShow);        // 0x0048ded0: builds or hides the box drawn around a node
int CollideMobileActor(NodeCollideRecord* pRecord);     // 0x0055ef30
int CollideMobileObject(NodeCollideRecord* pRecord);    // 0x0055f300

#define MIN_BOUND_RADIUS 0.01f   // below it the node's bound is out of date

// NetImmerse's NiBound.
struct NiBound {
    NiPoint3 m_kCentre;   // +0x00
    float m_fRadius;      // +0x0C
};

static inline PhysicalObject* GetPhysicalObject(Reference* pReference) { return (PhysicalObject*)pReference->m_pBaseObject; }

static inline void ShowBox(NiNode* pNode, bool bShow) { ShowBoundingBox(pNode, bShow); }

static inline float GetBoundRadius(NiNode* pNode) { return ((NiBound*)pNode->GetWorldBound())->m_fRadius; }

#endif // GAME_COLLISION_BOX_SETUP_H
