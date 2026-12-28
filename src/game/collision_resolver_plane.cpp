// CollisionResolver: where a ray meets a plane.
#include <math.h>
#include <game/mobile.h>

// UnitVector (game/unit_vector.h) for the direction of a ray. The scaling is written another
// way, which shows in the order of the sums below.
struct RayDirection : public NiPoint3 {
    RayDirection(const NiPoint3& kPoint) {
        x = kPoint.x;
        y = kPoint.y;
        z = kPoint.z;
    }
    double GetLength() const { return sqrt(x * x + y * y + z * z); }
    // Makes the length 1, the zero vector when it is tiny, and returns the old one.
    float Unitize() {
        float fLength = (float)GetLength();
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

static inline float Dot(const NiPoint3& kA, const NiPoint3& kB) {
    return kA.x * kB.x + kA.y * kB.y + kA.z * kB.z;
}

static inline bool IsNearZero(float f) {
    return f > 0.0f ? f < 0.001f : -f < 0.001f;
}

bool CollisionResolver::IntersectRayPlane(const NiPoint3* pOrigin, const NiPoint3* pDirection, const NiPoint3* pOnPlane,
                                          const NiPoint3* pNormal, NiPoint3* pResult) {   // 0x00553560
    RayDirection kDirection(*pDirection);
    float fLength = kDirection.Unitize();
    if (fLength != 0.0f) {
        float fPlane = -Dot(*pOnPlane, *pNormal);
        float fDistance = Dot(*pOrigin, *pNormal) + fPlane;
        float fApproach = Dot(*pDirection, *pNormal);
        if (!IsNearZero(fApproach)) {
            float fTime = -(fDistance / fApproach);
            NiPoint3 kStep(pDirection->x * fTime, pDirection->y * fTime, pDirection->z * fTime);
            NiPoint3 kEnd(pOrigin->x + kStep.x, pOrigin->y + kStep.y, pOrigin->z + kStep.z);
            *pResult = kEnd;
            return true;
        }
    }
    return false;
}
