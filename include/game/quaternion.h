// A rotation as a quaternion (NetImmerse's NiQuaternion; only what the game
// files need). Working names.
#ifndef GAME_QUATERNION_H
#define GAME_QUATERNION_H

#include <game/ni_matrix.h>
#include <ni/NiPoint3.h>

struct Quaternion {
    Quaternion() {}
    Quaternion(float fW, float fX, float fY, float fZ);                // 0x006fb5b0
    Quaternion& operator=(const Quaternion& kOther);                   // 0x006ed100 (folded)
    Quaternion* FromAngleAxis(float fAngle, const NiPoint3& kAxis);    // 0x006fb5d0
    void ToRotation(NiMatrix3& kMatrix);                               // 0x006fbef0
    void FromRotation(const NiMatrix3& kMatrix);                       // 0x006fbfc0

    static const Quaternion IDENTITY;                                  // 0x007ded64

    float m_fW, m_fX, m_fY, m_fZ;
};

extern const NiPoint3 g_kVfxUpAxis;     // 0x007de6c0: (0, 0, 1)

#endif // GAME_QUATERNION_H
