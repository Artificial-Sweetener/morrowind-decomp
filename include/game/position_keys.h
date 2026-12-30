// The keys of a node's position in an animation (NiPosKey and its kinds). Working names.
#ifndef GAME_POSITION_KEYS_H
#define GAME_POSITION_KEYS_H

#include <game/node_controllers.h>
#include <ni/NiPoint3.h>

// Also the linear key, which has nothing more.
struct PositionKey : public AnimationKey {
    typedef void (*FillFunction)(PositionKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType);

    PositionKey() {}
    const NiPoint3& GetValue() const { return m_kValue; }
    void SetValue(const NiPoint3& kValue) { m_kValue = kValue; }

    // Works out what the kinds of keys keep besides their own values.
    static void FillDerivedValues(PositionKey* pKeys, unsigned int uiKeys, AnimationKey::KeyType eType) {
        ms_apFillFunctions[eType](pKeys, uiKeys, eType);
    }

    NiPoint3 m_kValue;                 // +0x04

    static FillFunction ms_apFillFunctions[];   // 0x007df87c: by KeyType
};
MW_ASSERT_SIZE(PositionKey, 0x10);

struct BezierPositionKey : public PositionKey {
    BezierPositionKey() {}
    const NiPoint3& GetInTangent() const { return m_kInTangent; }
    const NiPoint3& GetOutTangent() const { return m_kOutTangent; }
    void SetInTangent(const NiPoint3& kTangent) { m_kInTangent = kTangent; }
    void SetOutTangent(const NiPoint3& kTangent) { m_kOutTangent = kTangent; }

    NiPoint3 m_kInTangent;             // +0x10
    NiPoint3 m_kOutTangent;            // +0x1C
    NiPoint3 m_akDerived[2];           // +0x28
};
MW_ASSERT_SIZE(BezierPositionKey, 0x40);

// Tension, continuity and bias.
struct TcbPositionKey : public PositionKey {
    TcbPositionKey() {}
    float GetTension() const { return m_fTension; }
    float GetContinuity() const { return m_fContinuity; }
    float GetBias() const { return m_fBias; }
    void SetTension(float fTension) { m_fTension = fTension; }
    void SetContinuity(float fContinuity) { m_fContinuity = fContinuity; }
    void SetBias(float fBias) { m_fBias = fBias; }

    float m_fTension;                  // +0x10
    float m_fContinuity;               // +0x14
    float m_fBias;                     // +0x18
    NiPoint3 m_akDerived[4];           // +0x1C
};
MW_ASSERT_SIZE(TcbPositionKey, 0x4C);

#endif // GAME_POSITION_KEYS_H
