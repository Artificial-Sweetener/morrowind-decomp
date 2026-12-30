#ifndef GAME_NI_POINT2_H
#define GAME_NI_POINT2_H

#include <math.h>

// NetImmerse's NiPoint2 (only what the game files need).
struct NiPoint2 {
    NiPoint2() {}
    NiPoint2(const NiPoint2& kPoint);   // 0x006f19c0
    void operator-=(const NiPoint2& kPoint) {
        x -= kPoint.x;
        y -= kPoint.y;
    }
    void Unitize() {
        float fLength = (float)sqrt(x * x + y * y);
        if (fLength > 1e-06f) {
            float fInverse = 1.0f / fLength;
            x *= fInverse;
            y *= fInverse;
        } else {
            x = 0.0f;
            y = 0.0f;
        }
    }
    static const NiPoint2 ZERO;         // 0x007ded80
    static const NiPoint2 UNIT_Y;       // 0x007ded94

    float x;
    float y;
};

#endif // GAME_NI_POINT2_H
