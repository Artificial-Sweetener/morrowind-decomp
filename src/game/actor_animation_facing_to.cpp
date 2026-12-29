// ActorAnimationController::GetFacingTo: the heading from the actor to a point.
#include <math.h>
#include <game/actor_animation_controller.h>
#include <game/mobile.h>
#include <ni/NiPoint3.h>

struct Direction : public NiPoint3 {
    Direction() {}
    Direction(float fX, float fY, float fZ) { x = fX; y = fY; z = fZ; }
    void operator=(const NiPoint3& kPoint) { x = kPoint.x; y = kPoint.y; z = kPoint.z; }
    void Normalize() {
        // The brackets give the original's order of the sum.
        float fLength = (float)sqrt(x * x + y * y + (z) * (z));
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

// From 0 to two pi, seen from above, as GetHeading gives it. Working name.
float ActorAnimationController::GetFacingTo(NiPoint3* pPoint) {   // 0x0053efa0
    NiPoint3 kZero;
    kZero = NiPoint3::ZERO;
    Direction kAxis;   // the direction of heading 0
    kAxis = kZero;
    kAxis.y = 1.0f;
    NiPoint3* pPosition = m_pMobileActor->GetReferencePosition();
    Direction kOffset(pPoint->x - pPosition->x, pPoint->y - pPosition->y, 0.0f);
    kAxis.Normalize();

    Direction kTo;
    float fLength = (float)sqrt(kOffset.y * kOffset.y + kOffset.x * kOffset.x + kOffset.z * kOffset.z);
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        kTo.x = kOffset.x * fInverse;
        kTo.y = kOffset.y * fInverse;
        kTo.z = kOffset.z * fInverse;
    } else {
        kTo.x = 0.0f;
        kTo.y = 0.0f;
        kTo.z = 0.0f;
    }

    float fDot = kAxis.x * kTo.x + kAxis.y * kTo.y + kAxis.z * kTo.z;
    float fHeading = (float)acos(fDot);
    if (kTo.x * kTo.y >= 0.0f) {
        if (fDot < 0.0f) fHeading = -fHeading;
    } else if (fDot >= 0.0f) {
        fHeading = -fHeading;
    }
    if (fHeading < 0.0f) fHeading += 6.2831855f;
    return fHeading;
}
