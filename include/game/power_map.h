// The powers an actor has used (MobileActor::m_aPowers): each may be cast only
// once in a while.
#ifndef GAME_POWER_MAP_H
#define GAME_POWER_MAP_H

#include <game/mobile.h>
#include <game/string_map.h>

typedef GameMapBase<BaseObject*, double> PowerMap;   // a power and the game time it was last used

static inline PowerMap* GetPowers(MobileActor* pActor) { return (PowerMap*)pActor->m_aPowers; }

#endif // GAME_POWER_MAP_H
