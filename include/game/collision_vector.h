// The vector that the collision resolver works with, its ray and plane test, and
// small helpers that several of its functions expand.
#ifndef GAME_COLLISION_VECTOR_H
#define GAME_COLLISION_VECTOR_H

#include <math.h>
#include <game/mobile.h>
#include <game/point_argument.h>

// A NiPoint3 whose arithmetic stays out of line, as the resolver's functions call
// it. Working type: only the operations seen so far.
class CollisionVector : public NiPoint3 {
public:
    CollisionVector() {}
    CollisionVector(const CollisionVector& kOther);            // 0x0040a7e0
    CollisionVector(const NiPoint3& kPoint);                   // 0x0040a7e0
    CollisionVector(float fX, float fY, float fZ);             // 0x004057e0
    void Set(float fX, float fY, float fZ);                    // 0x004057e0: the constructor, called on a point there is
    CollisionVector& operator=(const CollisionVector& kOther) {
        x = kOther.x;
        y = kOther.y;
        z = kOther.z;
        return *this;
    }
    CollisionVector& operator=(const NiPoint3& kPoint) {
        x = kPoint.x;
        y = kPoint.y;
        z = kPoint.z;
        return *this;
    }

    CollisionVector operator+(const NiPoint3& kOther) const;   // 0x00438820
    CollisionVector operator-(const NiPoint3& kOther) const;   // 0x00438850
    float operator*(const NiPoint3& kOther) const;             // 0x00438880: the dot product
    CollisionVector operator*(float f) const;                  // 0x004521a0
    CollisionVector operator/(float f) const;                  // 0x00659de0
    // Makes the length 1, the zero vector when it is tiny, and returns the old one.
    float Normalize();                                         // 0x00553b00
    bool operator==(const NiPoint3& kOther) const;             // 0x00442270

    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetZ() const { return z; }
    void SetScaled(const NiPoint3& kPoint, float f) { Set(kPoint.x * f, kPoint.y * f, kPoint.z * f); }
    float Dot(const NiPoint3& kOther) const { return x * kOther.x + y * kOther.y + z * kOther.z; }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    // Normalize, expanded in place.
    float Unitize() {
        float fLength = Length();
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
    // The same, with each part multiplied in place: a different instruction order.
    float UnitizeInPlace() {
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
            fLength = 0.0f;
        }
        return fLength;
    }
};

CollisionVector operator*(float f, const NiPoint3& kPoint);    // 0x00476820
bool NearlyEqual(float fA, float fB);                          // 0x005547e0: to within 0.001

// With this inline call VC6 stores the plane constant before pushing the next point in TerrainFalling.
static inline float PlaneDot(const CollisionVector& kNormal, const NiPoint3& kPoint) {
    return kNormal * kPoint;
}

// Where the line through kPoint along kDirection meets a plane, given by a point on
// it and its normal. False when there is no direction or it runs along the plane.
// CollisionResolver::IntersectRayPlane, expanded in place.
static inline bool IntersectPlane(const CollisionVector& kPoint, const CollisionVector& kDirection, const NiPoint3& kOnPlane,
                                  const CollisionVector& kNormal, NiPoint3* pResult) {
    CollisionVector kUnit(kDirection);
    if (kUnit.Normalize() == 0.0f) return false;
    float fPlane = -PlaneDot(kNormal, kOnPlane);
    float fDistance = PlaneDot(kNormal, kPoint) + fPlane;
    float fApproach = PlaneDot(kNormal, kDirection);
    if (NearlyEqual(fApproach, 0.0f)) return false;
    CopyPoint(pResult, &(kPoint + -(fDistance / fApproach) * kDirection));
    return true;
}

// To within 0.001.
static inline bool IsNearZero(float f) {
    return f > 0.0f ? f < 0.001f : -f < 0.001f;
}

static inline void UnpackNormal(CollisionVector& kNormal, const PackedNormal& kPacked) {
    NiPoint3 kUnpacked;
    kPacked.Unpack(kUnpacked);
    CopyPoint(&kNormal, &kUnpacked);
}

static inline void SetDifference(CollisionVector& kResult, const NiPoint3& kA, const NiPoint3& kB) {
    CollisionVector kDifference(kA.x - kB.x, kA.y - kB.y, kA.z - kB.z);
    kResult = kDifference;
}

#endif // GAME_COLLISION_VECTOR_H
