// The controllers that animate a scene object (NetImmerse's NiTimeController;
// its own header does not declare it yet).
#ifndef GAME_NODE_CONTROLLERS_H
#define GAME_NODE_CONTROLLERS_H

#include <game/quaternion.h>
#include <ni/NiAVObject.h>
#include <ni/NiClasses.h>

class Texture;

// The largest float; a controller started at minus this is always past its start.
extern const float NI_INFINITY;        // 0x007511e4: working name

class NodeController : public NiRefObject {
public:
    NodeController();                  // 0x006fc540

    // Where these are in the flags.
    enum FlagBit { TIMING_BIT = 0, CYCLE_SHIFT = 1, ACTIVE_BIT = 3 };
    enum TimingType { TIMING_APP_TIME, TIMING_APP_INIT };
    enum CycleType { CYCLE_LOOP, CYCLE_REVERSE, CYCLE_CLAMP };

    void SetFlag(bool bSet, unsigned char ucBit) {   // 0x0051d2b0 out of line
        if (bSet) m_usFlags |= 1 << ucBit;
        else m_usFlags &= ~(1 << ucBit);
    }
    void SetTimingType(TimingType eType) {
        SetFlag(eType == TIMING_APP_INIT, TIMING_BIT);
        SetActive(false);
    }
    void SetCycleType(CycleType eType) { m_usFlags = (m_usFlags & ~(3 << CYCLE_SHIFT)) | (eType << CYCLE_SHIFT); }

    // The first ten are NiObject's.
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* CreateClone();
    virtual void LoadBinary(void* pStream);
    virtual void LinkObject(void* pStream);
    virtual bool RegisterStreamables(void* pStream);
    virtual void SaveBinary(void* pStream);
    virtual bool IsEqual(NiObject* pObject);
    virtual void AddViewerStrings(void* pStrings);
    virtual void ProcessClone(void* pCloningProcess);
    virtual void CreateRendererData();
    virtual void Start(float fTime);                  // 0x2C
    virtual void Stop();                              // 0x30
    virtual void Update(float fTime);                 // 0x34
    virtual void SetTarget(NiRefObject* pTarget);     // 0x38

    void SetActive(bool bActive) { SetFlag(bActive, ACTIVE_BIT); }
    void SetFrequency(float fFrequency) { m_fFrequency = fFrequency; }
    void SetPhase(float fPhase) { m_fPhase = fPhase; }
    void SetBeginKeyTime(float fTime) { m_fBeginKeyTime = fTime; }
    void SetEndKeyTime(float fTime) { m_fEndKeyTime = fTime; }
    float GetBeginKeyTime() const { return m_fBeginKeyTime; }
    float GetEndKeyTime() const { return m_fEndKeyTime; }

    unsigned short m_usFlags;          // +0x08
    float m_fFrequency;                // +0x0C
    float m_fPhase;                    // +0x10
    float m_fBeginKeyTime;             // +0x14
    float m_fEndKeyTime;               // +0x18
    float m_fStartTime;                // +0x1C
    float m_fLastTime;                 // +0x20: since the start
    float m_fLastScaledTime;           // +0x24
    NiRefObject* m_pTarget;            // +0x28
    NodeController* m_pNext;           // +0x2C
    bool m_bUpdateNeeded;              // +0x30
};
MW_ASSERT_OFFSET(NodeController, m_pNext, 0x2C);

// Plays textures one after the other (NiFlipController).
class FlipController : public NodeController {
public:
    FlipController();                                 // 0x007156e0
    void SetTexture(Texture* pTexture, unsigned int uiIndex);   // 0x00715840
    void SetFirstTime(float fTime);                   // 0x00715a20: working name
    void SetSecondsPerFrame(float fSeconds);          // 0x00715a40

    char m_pad34[0x54 - 0x34];
    float m_fFirstTime;                // +0x54: when the first texture shows
    float m_fDuration;                 // +0x58: of all the textures
    float m_fSecondsPerFrame;          // +0x5C
};
MW_ASSERT_SIZE(FlipController, 0x60);

// A value at a time (NiAnimationKey). The kinds of keys follow it.
struct AnimationKey {
    enum KeyType { KEY_NONE, KEY_LINEAR, KEY_BEZIER, KEY_TCB, KEY_EULER };

    AnimationKey() {}
    ~AnimationKey() {}
    float GetTime() const { return m_fTime; }
    void SetTime(float fTime) { m_fTime = fTime; }

    float m_fTime;                     // +0x00
};

// NiFloatKey.
struct FloatKey : public AnimationKey {
    FloatKey() {}
    void SetValue(float fValue) { m_fValue = fValue; }

    float m_fValue;                    // +0x04
};

// NiRotKey.
struct RotationKey : public AnimationKey {
    RotationKey() : m_kValue(0.0f, 0.0f, 0.0f, 0.0f) {}   // 0x0051f1b0
    void SetValue(const Quaternion& kValue) { m_kValue = kValue; }

    Quaternion m_kValue;               // +0x04
};
MW_ASSERT_SIZE(RotationKey, 0x14);

// Values over time (NiFloatData). It takes over the array of keys, which has to
// come from new.
class FloatData : public NiRefObject {
public:
    FloatData() {
        m_uiKeys = 0;
        m_pKeys = 0;
        m_eKeyType = AnimationKey::KEY_NONE;
    }
    virtual ~FloatData();
    void SetKeys(FloatKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType);   // 0x007129c0

    unsigned int m_uiKeys;             // +0x08
    FloatKey* m_pKeys;                 // +0x0C
    AnimationKey::KeyType m_eKeyType;  // +0x10
};
MW_ASSERT_SIZE(FloatData, 0x14);

// NiFloatController.
class FloatController : public NodeController {
public:
    FloatController(FloatData* pData);   // 0x0051f100

    unsigned int m_uiLastIndex;        // +0x34
    NiPointer<FloatData> m_spData;     // +0x38
};

// Fades a material (NiAlphaController).
class AlphaController : public FloatController {
public:
    AlphaController(FloatData* pData) : FloatController(pData) {}
    virtual ~AlphaController();
};
MW_ASSERT_SIZE(AlphaController, 0x3C);

struct PositionKey;

// The movement of a node (NiKeyframeData). It takes over the arrays, as
// FloatData does.
class KeyframeData : public NiRefObject {
public:
    KeyframeData();                    // 0x0070d280
    void SetRotationKeys(RotationKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType);   // 0x0070d470
    void SetScaleKeys(FloatKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType);         // 0x0070d4d0

    unsigned int m_uiRotationKeys;     // +0x08
    RotationKey* m_pRotationKeys;      // +0x0C
    AnimationKey::KeyType m_eRotationKeyType;   // +0x10
    unsigned int m_uiPositionKeys;     // +0x14
    PositionKey* m_pPositionKeys;      // +0x18: position_keys.h
    AnimationKey::KeyType m_ePositionKeyType;   // +0x1C
    unsigned int m_uiScaleKeys;        // +0x20
    FloatKey* m_pScaleKeys;            // +0x24
    AnimationKey::KeyType m_eScaleKeyType;      // +0x28
};
MW_ASSERT_SIZE(KeyframeData, 0x2C);

// Moves, turns and scales a node (NiKeyframeController).
class KeyframeController : public NodeController {
public:
    KeyframeController(KeyframeData* pData);   // 0x0070e010
    // bNewTimes sets the first and the last time from the keys.
    void SetPositionKeys(PositionKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType, bool bNewTimes);   // 0x0070e0f0
    void FindKeyTimes();                       // 0x0070e1b0: working name
    void SetData(KeyframeData* pData) {
        m_spKeys = pData;
        m_uiLastRotationIndex = 0;
        m_uiLastScaleIndex = 0;
        m_uiLastPositionIndex = 0;
        if (m_fBeginKeyTime == NI_INFINITY || -NI_INFINITY == m_fEndKeyTime) FindKeyTimes();
    }

    unsigned int m_uiLastRotationIndex;   // +0x34
    unsigned int m_uiLastPositionIndex;   // +0x38
    unsigned int m_uiLastScaleIndex;      // +0x3C
    NiPointer<KeyframeData> m_spKeys;     // +0x40
};
MW_ASSERT_SIZE(KeyframeController, 0x44);

// Cast a scene object to this to get its first controller
// (NiObjectNET::GetControllers).
struct ControlledObject {
    NodeController* GetControllers();  // 0x006ea440
};

#endif // GAME_NODE_CONTROLLERS_H
