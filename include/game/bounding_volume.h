// The bounding volumes that scene nodes collide as (NiAVObject's model volume,
// which include/ni does not declare yet).
#ifndef GAME_BOUNDING_VOLUME_H
#define GAME_BOUNDING_VOLUME_H

#include <game/mobile.h>
#include <game/reference.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

// The slots before GetHitPart are not named yet.
struct NiBoundingVolume {
    virtual ~NiBoundingVolume();         // 0x00
    virtual void Slot04();
    virtual void Slot08();
    virtual int GetType();               // 0x0C: working name; 1 for a box
    // Which of a union's volumes was hit; 0 for a single volume. Working name.
    virtual int GetHitPart();            // 0x10
};

struct NiBoxBV : public NiBoundingVolume {
    NiBoxBV(const NiPoint3& kExtents, const NiPoint3& kCentre, const NiPoint3& kAxisX, const NiPoint3& kAxisY, const NiPoint3& kAxisZ);   // 0x00694c10
    void SetExtent(int iAxis, float fExtent) { m_afExtents[iAxis] = fExtent; }

    NiPoint3 m_kCentre;           // +0x04
    NiPoint3 m_akAxes[3];         // +0x10
    float m_afExtents[3];        // +0x34: half the size along each axis
};
MW_ASSERT_SIZE(NiBoxBV, 0x40);

// Several volumes together: a NiTArray of them after the vtable.
struct NiUnionBV : public NiBoundingVolume {
    NiUnionBV();                                 // 0x006a1610
    void AddVolume(NiBoundingVolume* pVolume);   // 0x006a1700: unless it is in already; working name

    void* m_pArrayVTable;        // +0x04
    NiBoundingVolume** m_ppVolumes;   // +0x08
    unsigned int m_uiMaxSize;    // +0x0C
    unsigned int m_uiSize;       // +0x10
    unsigned int m_uiCount;      // +0x14: without the empty places
    unsigned int m_uiGrowBy;     // +0x18
    int m_iUnknown1C;            // +0x1C

    NiBoundingVolume* GetAt(unsigned int ui) const { return ui < m_uiSize ? m_ppVolumes[ui] : 0; }
};
MW_ASSERT_SIZE(NiUnionBV, 0x20);

// What a collision callback is told. Working names.
struct NodeCollideRecord {
    NiNode* m_pCollider;         // +0x00
    NiNode* m_pCollidee;         // +0x04: what the collision group holds
    NiAVObject* m_pShape;        // +0x08: the part of it that was hit
    int m_iUnknown0C;            // +0x0C
    float m_fTime;               // +0x10
    NiPoint3 m_kPoint;           // +0x14
    NiPoint3 m_kNormal20;        // +0x20
    NiPoint3 m_kNormal;          // +0x2C: of the side that was hit
};

// The part of a scene node that says how it collides. Names after MWSE's.
struct NodeCollision {
    // Takes the volume, and makes the world space copy of it.
    void SetModelVolume(NiBoundingVolume* pVolume);   // 0x006eb590

    char m_pad00[0x78];
    NiBoundingVolume* m_pModelVolume;   // +0x78
    NiBoundingVolume* m_pWorldVolume;   // +0x7C
    int (*m_pfnCollideCallback)(NodeCollideRecord* pRecord);   // +0x80
    void* m_pCollideUserData;           // +0x84
};

// The box of a mobile. Actors that lie down have a union whose second volume is it.
static inline NiBoxBV* GetBoxBV(MobileObject* pMobile) {
    if (pMobile->GetActorBit(MOBILE_BIT_USES_UNION_BV)) {   // MOBILE_FLAG_USES_UNION_BV
        NodeCollision* pNode = (NodeCollision*)(NiNode*)pMobile->m_pReference->m_spSceneNode;
        return (NiBoxBV*)((NiUnionBV*)pNode->m_pModelVolume)->GetAt(1);
    }
    NodeCollision* pNode = (NodeCollision*)(NiNode*)pMobile->m_pReference->m_spSceneNode;
    return (NiBoxBV*)pNode->m_pModelVolume;
}

#endif // GAME_BOUNDING_VOLUME_H
