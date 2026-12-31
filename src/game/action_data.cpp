// ActionData: its start values, target setters and packed directions.
#include <game/mobile.h>
#include <game/vector3.h>
#include <ni/NiPoint3.h>
#include <float.h>

static inline void CopyDirection(short* psTo, const short* psFrom) {
    psTo[0] = psFrom[0];
    psTo[1] = psFrom[1];
    psTo[2] = psFrom[2];
}

ActionData::ActionData() {   // 0x0052e7a0
    m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
    m_ucAnimStateAttack = ATTACK_STATE_IDLE;
    m_ucBlockingState = 0;
    m_ucPhysicalAttackType = 0;
    m_ucAnimSectionCurrentAction = 0;
    m_usLastBarterHoursPassed = 0;
    m_sFightAttrCombatChange = 0;
    m_sDispositionCombatChange = 0;
    m_fLastWitnessedCrimeTimestamp = 0.0f;
    m_sRescaledFacingBeforeCombat = 0;
    m_ucAnimGroupStunEffect = 0xFF;
    m_ucAnimGroupBlocking = 0xFF;
    m_ucAnimGroupCurrentAction = 0xFF;
    m_kLastPositionBeforeCombat = NiPoint3::ZERO;
    m_kWalkDestination = NiPoint3::ZERO;
    m_pTarget = 0;
    m_pHitTarget = 0;
    m_pStolenFromFactionOrNPC = 0;
    m_pNockedProjectile = 0;
    m_fAttackSwing = 0.0f;
    m_fSwingTimer = 0.0f;
    m_fPhysicalDamage = 0.0f;
    m_sCountAIPackages = -1;
    CopyDirection(m_asQuantizedHitAngle, g_asZeroDirection);
    m_bAttackWasBlocked = false;
    m_kHomePosition.x = FLT_MAX;
    m_kHomePosition.y = 0.0f;
    m_kHomePosition.z = 0.0f;
    m_kUnknown48 = NiPoint3::ZERO;
}

void ActionData::SetTarget(MobileActor* pActor, int iUnused) {
    if (pActor) m_pTarget = pActor;
    else m_pTarget = 0;
}

void ActionData::SetHitTarget(MobileActor* pActor, int iUnused) {
    if (pActor) m_pHitTarget = pActor;
    else m_pHitTarget = 0;
}

Vector3 UnpackDirection(QuantizedDirection kPacked) {
    Vector3 kResult;
    kResult.x = kPacked.x * (1.0f / 16384.0f);
    kResult.y = kPacked.y * (1.0f / 16384.0f);
    kResult.z = kPacked.z * (1.0f / 16384.0f);
    return kResult;
}
