// SplashController::SpawnBloodSplash.
#include <math.h>
#include <game/actor.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/splash_controller.h>
#include <game/util.h>
#include <game/world_controller.h>

// An actor's width and height are stored in 32nds.
static inline float GetWidth(MobileActor* pActor) { return (float)(pActor->m_usWidthRescaled * 0.03125f); }

static inline float GetHeight(MobileActor* pActor) { return (float)(pActor->m_usHeightRescaled * 0.03125f); }

static inline NiPoint3 Difference(const NiPoint3& a, const NiPoint3& b) { return NiPoint3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline NiPoint3 Sum(const NiPoint3& a, const NiPoint3& b) { return NiPoint3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline NiPoint3 Scale(float f, const NiPoint3& kPoint) { return NiPoint3(kPoint.x * f, kPoint.y * f, kPoint.z * f); }

static inline void Unitize(NiPoint3& kPoint) {
    double fZ = kPoint.z;
    double fY = kPoint.y;
    float fLength = (float)sqrt(kPoint.x * kPoint.x + fY * fY + fZ * fZ);
    if (fLength > 0.000001f) {
        float fInverse = 1.0f / fLength;
        kPoint.x *= fInverse;
        kPoint.y *= fInverse;
        kPoint.z *= fInverse;
    } else {
        kPoint.x = 0.0f;
        kPoint.y = 0.0f;
        kPoint.z = 0.0f;
    }
}

// The blood of a hit appears on the side of the defender that faces the
// attacker, at a random height and a little to one side. The player's own blood
// is not shown.
// The step to one side is always along the world's x axis, whichever way the
// two actors stand.
void SplashController::SpawnBloodSplash(MobileActor* pDefender, MobileActor* pAttacker) {   // 0x0054b8b0
    if (pDefender == (MobileActor*)g_pWorldController->GetMobilePlayer()) return;
    int iHalfWidth = (int)(GetWidth(pDefender) * 0.5f);
    float fSide = (float)(TES3_Rand(0) % iHalfWidth) - iHalfWidth * 0.5f;
    float fUp = (float)(TES3_Rand(0) % (int)(GetHeight(pDefender) * 0.8f));
    NiPoint3 kPosition(fSide, 0.0f, GetHeight(pDefender) * 0.2f + fUp);
    NiPoint3 kDirection = Difference(pAttacker->m_pReference->m_kPosition, pDefender->m_pReference->m_kPosition);
    Unitize(kDirection);
    NiPoint3 kEdge = Sum(Scale(GetWidth(pDefender), kDirection), pDefender->m_pReference->m_kPosition);
    kPosition.x += kEdge.x;
    kPosition.y += kEdge.y;
    kPosition.z += kEdge.z;
    int iBloodType = pDefender->GetActorBase()->GetBloodType();
    Spawn(&kPosition, iBloodType, pAttacker->m_kActionData.m_fAttackSwing);
}
