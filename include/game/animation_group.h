// TES3::AnimationGroup: the timing of one animation group in a model's text
// keys (MWSE layout).
#ifndef GAME_ANIMATION_GROUP_H
#define GAME_ANIMATION_GROUP_H

#include <game/object.h>

class Sound;

enum { ANIM_ACTION_COUNT = 39, ATTACK_KIND_COUNT = 8 };

// The names of the actions of each kind of group (ATTACK_KIND_*), one kind to a
// column, which an empty name ends. Working name.
extern const char* g_aapcAnimationActionNames[ANIM_ACTION_COUNT][ATTACK_KIND_COUNT];   // 0x0078abc8

class AnimationGroup : public BaseObject {
public:
    // A sound that plays when the group reaches a frame.
    struct SoundGenKey {
        int m_iFrame;                              // +0x00
        float m_fTime;                             // +0x04: set by CalculateTimes
        unsigned char m_ucVolume;                  // +0x08
        float m_fPitch;                            // +0x0C
        Sound* m_pSound;                           // +0x10
    };

    AnimationGroup(unsigned char ucGroup);         // 0x004927f0
    virtual ~AnimationGroup();                     // 0x00492880

    // Adds a list of groups at the end of this one's. Working name.
    void Append(AnimationGroup* pGroups);          // 0x004928c0
    // Makes room for the frames of the actions that such a group has. Working name.
    void SetGroup(unsigned char ucGroup);          // 0x004928f0
    // Keeps the keys there are; new ones are at frame 0 with no sound. Working name.
    void SetSoundGenCount(unsigned int uiCount);   // 0x00492980
    // False for an action the group does not have. Working name.
    bool SetActionFrame(unsigned int uiAction, int iFrame);   // 0x00492c70

    // Turns the frames of the actions and sounds into seconds. Working name.
    void CalculateTimes();                         // 0x00492b70
    // 0, with a warning, for an action the group does not have. Working name.
    float GetActionTime(int iAction);              // 0x00492ce0

    // The first four do nothing for a key that does not exist. Working names.
    void SetSoundFrame(unsigned int uiKey, int iFrame);     // 0x00492ae0
    void SetSound(unsigned int uiKey, Sound* pSound);       // 0x00492b00
    void SetSoundVolume(unsigned int uiKey, float fVolume); // 0x00492b20: 0 to 1
    void SetSoundPitch(unsigned int uiKey, float fPitch);   // 0x00492b50
    SoundGenKey* GetSoundGenKey(unsigned int uiKey);        // 0x00492c50: null past the end
    unsigned char GetGroup() const { return m_ucGroup; }
    unsigned int GetSoundGenCount() const { return m_uiSoundGenCount; }
    void ClearSoundGenKey(unsigned int uiKey) {
        m_pSoundGenKeys[uiKey].m_iFrame = 0;
        m_pSoundGenKeys[uiKey].m_pSound = 0;
        m_pSoundGenKeys[uiKey].m_fTime = 0.0f;
        m_pSoundGenKeys[uiKey].m_ucVolume = 250;
        m_pSoundGenKeys[uiKey].m_fPitch = 1.0f;
    }

    unsigned char m_ucGroup;                       // +0x10: ANIM_GROUP_*
    unsigned int m_uiActionCount;                  // +0x14
    int* m_piActionFrames;                         // +0x18
    float* m_pfActionTimes;                        // +0x1C: null until CalculateTimes
    AnimationGroup* m_pNextGroup;                  // +0x20
    unsigned int m_uiSoundGenCount;                // +0x24
    SoundGenKey* m_pSoundGenKeys;                  // +0x28
};
MW_ASSERT_OFFSET(AnimationGroup, m_pSoundGenKeys, 0x28);
MW_ASSERT_SIZE(AnimationGroup, 0x2C);

// Deletes a list of them. Working name.
void DeleteAnimationGroups(AnimationGroup* pGroups);   // 0x004c3ae0

#endif // GAME_ANIMATION_GROUP_H
