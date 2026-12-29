// TES3::AnimationGroup: the times of its actions and sounds.
#include <float.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <game/anim_group.h>
#include <game/animation_group.h>
#include <game/debug.h>
#include <game/object_type.h>

// Frames in the text keys are fifteenths of a second.
#define SECONDS_PER_FRAME (1.0f / 15.0f)

AnimationGroup::AnimationGroup(unsigned char ucGroup) {   // 0x004927f0
    m_piActionFrames = 0;
    m_pfActionTimes = 0;
    m_pSoundGenKeys = 0;
    m_pNextGroup = 0;
    SetGroup(ucGroup);
    m_uiSoundGenCount = 0;
    m_kObjectType.m_iType = OBJECT_TYPE_ANIMATION_GROUP;
}

AnimationGroup::~AnimationGroup() {   // 0x00492880
    delete[] m_piActionFrames;
    delete[] m_pfActionTimes;
    free(m_pSoundGenKeys);
}

void AnimationGroup::Append(AnimationGroup* pGroups) {   // 0x004928c0
    AnimationGroup* pLast = this;
    while (pLast->m_pNextGroup) pLast = pLast->m_pNextGroup;
    pLast->m_pNextGroup = pGroups;
}

void AnimationGroup::SetGroup(unsigned char ucGroup) {   // 0x004928f0
    m_ucGroup = ucGroup;
    int iAction;
    for (iAction = 0; iAction < ANIM_ACTION_COUNT; iAction++) {
        if (!g_aapcAnimationActionNames[iAction][g_aiAnimGroupAttackKind[ucGroup]][0]) break;
    }
    m_uiActionCount = iAction;
    if (m_piActionFrames) delete[] m_piActionFrames;
    if (m_uiActionCount) {
        m_piActionFrames = new int[m_uiActionCount];
        memset(m_piActionFrames, 0, m_uiActionCount * sizeof(int));
    } else {
        m_piActionFrames = 0;
    }
}

void AnimationGroup::SetSoundGenCount(unsigned int uiCount) {   // 0x00492980
    unsigned int uiOldCount = m_uiSoundGenCount;
    m_uiSoundGenCount = uiCount;
    if (uiCount == 0) {
        free(m_pSoundGenKeys);
        m_pSoundGenKeys = 0;
    } else if (uiOldCount) {
        SoundGenKey* pOldKeys = (SoundGenKey*)malloc(uiOldCount * sizeof(SoundGenKey));
        memcpy(pOldKeys, m_pSoundGenKeys, uiOldCount * sizeof(SoundGenKey));
        m_pSoundGenKeys = (SoundGenKey*)realloc(m_pSoundGenKeys, m_uiSoundGenCount * sizeof(SoundGenKey));
        unsigned int uiKept = uiOldCount;
        if (uiKept > m_uiSoundGenCount) uiKept = m_uiSoundGenCount;
        memcpy(m_pSoundGenKeys, pOldKeys, uiKept * sizeof(SoundGenKey));
        free(pOldKeys);
        for (unsigned int i = uiOldCount; i < m_uiSoundGenCount; i++) ClearSoundGenKey(i);
    } else {
        m_pSoundGenKeys = (SoundGenKey*)malloc(m_uiSoundGenCount * sizeof(SoundGenKey));
        for (unsigned int i = 0; i < m_uiSoundGenCount; i++) ClearSoundGenKey(i);
    }
}

void AnimationGroup::SetSoundVolume(unsigned int uiKey, float fVolume) {   // 0x00492b20
    if (uiKey < m_uiSoundGenCount && m_pSoundGenKeys) {
        m_pSoundGenKeys[uiKey].m_ucVolume = (unsigned char)(fVolume * 250.0f);
    }
}

bool AnimationGroup::SetActionFrame(unsigned int uiAction, int iFrame) {   // 0x00492c70
    if (!m_piActionFrames) return false;
    if (uiAction >= m_uiActionCount) return false;
    if (_isnan(iFrame)) {
        ReportWarning("#QNAN value assigned to frame %i in anim %s.", uiAction, g_apcAnimationGroupNames[m_ucGroup]);
    }
    m_piActionFrames[uiAction] = iFrame;
    return true;
}

static inline AnimationGroup::SoundGenKey* GetKey(AnimationGroup* pGroup, unsigned int uiKey) {
    return uiKey < pGroup->m_uiSoundGenCount ? &pGroup->m_pSoundGenKeys[uiKey] : 0;
}

void AnimationGroup::CalculateTimes() {   // 0x00492b70
    if (m_pfActionTimes) return;
    if (m_uiActionCount) {
        m_pfActionTimes = new float[m_uiActionCount];
    } else {
        m_pfActionTimes = 0;
    }
    for (unsigned int i = 0; i < m_uiActionCount; i++) {
        m_pfActionTimes[i] = m_piActionFrames[i] * SECONDS_PER_FRAME;
        if (_isnan(m_pfActionTimes[i])) {
            ReportWarning("#QNAN time calced for frame %i of %i in anim %s.", i, m_uiActionCount,
                          g_apcAnimationGroupNames[m_ucGroup]);
        }
    }
    if (m_pSoundGenKeys) {
        for (unsigned int uiKey = 0; uiKey < m_uiSoundGenCount; uiKey++) {
            GetKey(this, uiKey)->m_fTime = GetKey(this, uiKey)->m_iFrame * SECONDS_PER_FRAME;
        }
    }
}

float AnimationGroup::GetActionTime(int iAction) {   // 0x00492ce0
    if (iAction < 0) {
        ReportWarning("Invalid anim group action (action %d too small) in %s (%d).", iAction,
                      g_apcAnimationGroupNames[m_ucGroup], m_ucGroup);
        return 0.0f;
    }
    if ((unsigned int)iAction >= m_uiActionCount) {
        ReportWarning("Invalid anim group action (action %d too big %d max) in %s (%d).", iAction, m_uiActionCount,
                      g_apcAnimationGroupNames[m_ucGroup], m_ucGroup);
        return 0.0f;
    }
    if (_isnan(m_pfActionTimes[iAction])) {
        ReportWarning("Time %d in group %d is QNAN", iAction, m_ucGroup);
        return 0.0f;
    }
    return m_pfActionTimes[iAction];
}
