// A point that is made one long, with its length found in place: the original
// expands the square root here, where Direction and Vector3 call NiPoint3::Length.
// Working type: only the operations seen so far.
#ifndef GAME_UNIT_VECTOR_H
#define GAME_UNIT_VECTOR_H

#include <math.h>
#include <ni/NiPoint3.h>

struct UnitVector : public NiPoint3 {
    UnitVector() {}
    UnitVector(const NiPoint3& k) { x = k.x; y = k.y; z = k.z; }
    float Dot(const NiPoint3& kOther) const { return x * kOther.x + y * kOther.y + z * kOther.z; }
    UnitVector& operator=(const NiPoint3& k) {
        x = k.x;
        y = k.y;
        z = k.z;
        return *this;
    }
    bool operator==(const NiPoint3& k) const { return x == k.x && y == k.y && z == k.z; }
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetZ() const { return z; }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    // Makes the length 1, the zero vector when it is tiny, and returns the old one.
    float Unitize() {
        float fLength = (float)GetLength();
        if (fLength > 0.000001f) {
            float fInverse = 1.0f / fLength;
            x = GetX() * fInverse;
            y = GetY() * fInverse;
            z = GetZ() * fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
            fLength = 0.0f;
        }
        return fLength;
    }
};

#endif  // GAME_UNIT_VECTOR_H
