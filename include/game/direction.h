// A point used as a direction. Working type: only the operations seen so far.
#ifndef GAME_DIRECTION_H
#define GAME_DIRECTION_H

#include <ni/NiPoint3.h>

struct Direction : public NiPoint3 {
    Direction& operator=(const NiPoint3& kPoint) {
        x = kPoint.x;
        y = kPoint.y;
        z = kPoint.z;
        return *this;
    }
    void Set(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    float Dot(const NiPoint3& kOther) const { return x * kOther.x + y * kOther.y + z * kOther.z; }
    // Makes the length 1; the zero vector when it is tiny.
    void Unitize() {
        float fLength = Length();
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x *= fInverse;
            y *= fInverse;
            z *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }
};

#endif // GAME_DIRECTION_H
