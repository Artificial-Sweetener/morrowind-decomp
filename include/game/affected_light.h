// NiDynamicEffect's list of affected nodes, on a light (ni/NiDynamicEffect.h does
// not declare these yet).
#ifndef GAME_AFFECTED_LIGHT_H
#define GAME_AFFECTED_LIGHT_H

class NiNode;

class AffectedLight {
public:
    void AttachAffectedNode(NiNode* pNode);         // 0x006f3790
    void DetachAffectedNode(NiNode* pNode);         // 0x006f37d0
};

#endif // GAME_AFFECTED_LIGHT_H
