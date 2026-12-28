// The velocity NetImmerse's collision system moves a node at.
#ifndef GAME_NODE_VELOCITY_H
#define GAME_NODE_VELOCITY_H

#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

// Zero for a node that has none. Working name.
static inline const NiPoint3& GetNodeVelocity(NiNode* pNode) {
    return pNode->m_pkVelocities ? *(const NiPoint3*)pNode->m_pkVelocities : NiPoint3::ZERO;
}

#endif // GAME_NODE_VELOCITY_H
