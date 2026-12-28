// CollisionResolver: putting an actor that is off the ground back on it.
#include <game/mobile.h>

// Only the player, and only when told to: everything else may stay in the air.
void CollisionResolver::ClampFlying(MobileActor* pActor, bool bAnyHeight) {   // 0x00552de0
    if (bAnyHeight && pActor->m_cActorType == ACTOR_TYPE_PLAYER) ClampWalking(pActor, bAnyHeight);
}
