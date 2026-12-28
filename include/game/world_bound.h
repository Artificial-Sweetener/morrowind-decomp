// The sphere round a scene object. NiAVObject.h does not lay it out.
#ifndef GAME_WORLD_BOUND_H
#define GAME_WORLD_BOUND_H

#include <ni/NiAVObject.h>

// NiBound, what NiAVObject::GetWorldBound returns.
struct WorldBound {
    NiPoint3 m_kCenter;   // +0x00
    float m_fRadius;      // +0x0C
};

static inline WorldBound* GetBound(NiAVObject* pObject) { return (WorldBound*)pObject->GetWorldBound(); }

#endif // GAME_WORLD_BOUND_H
