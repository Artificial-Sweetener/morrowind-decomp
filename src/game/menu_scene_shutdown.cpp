// Taking the race menu's preview head and hair out of its scene. Function names
// are working names.
#include <game/body_part.h>
#include <game/node_transform.h>
#include <ni/NiNode.h>

// Working names.
static NiPointer<NiNode> g_spRaceSexHead;           // 0x007d580c
static NiPointer<NiNode> g_spRaceSexHair;           // 0x007d57f8
extern BodyPart* g_pRaceSexHeadPart;                // 0x007d58b8
extern BodyPart* g_pRaceSexHairPart;                // 0x007d58b0

// The hair hangs from the head.
void UI_RaceSexReleaseHead() {
    if (g_spRaceSexHead) {
        NiNode* pParent = NODE_TRANSFORM(g_spRaceSexHead)->GetParent();
        if (pParent) pParent->DetachChild(g_spRaceSexHead);
    }
    if (g_spRaceSexHair) {
        NiNode* pParent = NODE_TRANSFORM(g_spRaceSexHair)->GetParent();
        if (pParent) pParent->DetachChild(g_spRaceSexHair);
    }
    g_spRaceSexHead = 0;
    if (g_pRaceSexHeadPart) g_pRaceSexHeadPart->ReleaseNode(0, 0, 0);
}

void UI_RaceSexReleaseHair() {
    if (g_spRaceSexHair) {
        NiNode* pParent = NODE_TRANSFORM(g_spRaceSexHair)->GetParent();
        if (pParent) pParent->DetachChild(g_spRaceSexHair);
        g_spRaceSexHair = 0;
    }
    if (g_pRaceSexHairPart) g_pRaceSexHairPart->ReleaseNode(0, 0, 0);
}
