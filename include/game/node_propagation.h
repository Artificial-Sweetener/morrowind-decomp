// Whether collision tests go on into a scene node's children, for a whole model.
#ifndef GAME_NODE_PROPAGATION_H
#define GAME_NODE_PROPAGATION_H

#include <ni/NiNode.h>

// Working names. The second one sets mode 1.
void SetPropagationModeOfAll(NiAVObject* pObject, int iMode);   // 0x00405600
void EnablePropagationOfAll(NiAVObject* pObject);               // 0x00405680

#endif // GAME_NODE_PROPAGATION_H
