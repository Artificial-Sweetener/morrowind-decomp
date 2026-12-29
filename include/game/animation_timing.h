#ifndef GAME_ANIMATION_TIMING_H
#define GAME_ANIMATION_TIMING_H

#include <game/animation_data.h>
#include <game/debug.h>

// Cast a scene object to this (NiObjectNET::GetName).
struct NamedObject {
    const char* GetName();                         // 0x006ea1b0
};

// Shared by GetActionTiming and the inlined lookups during root motion sampling.
inline float GetGroupActionTiming(AnimationData* pData, unsigned char ucGroup, int iAction) {
    if (ucGroup >= ANIM_GROUP_COUNT) {
        ReportWarning("Invalid anim group in '%s' (index %d too big).",
                      ((NamedObject*)pData->m_pActorNode)->GetName(), ucGroup);
        return 0.0f;
    }
    AnimationGroup* pGroup = pData->m_apAnimationGroups[ucGroup];
    if (!pGroup) {
        ReportWarning("No pointer in '%s' for this anim group %s (%d).", ((NamedObject*)pData->m_pActorNode)->GetName(),
                      g_apcAnimationGroupNames[ucGroup], ucGroup);
        return 0.0f;
    }
    return pGroup->GetActionTime(iAction);
}

#endif // GAME_ANIMATION_TIMING_H
