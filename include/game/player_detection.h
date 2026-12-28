// Whether an actor has noticed the sneaking player: MOBILE_FLAG_PLAYER_HIDDEN
// and MOBILE_FLAG_PLAYER_DETECTED read as one number. Working names.
#ifndef GAME_PLAYER_DETECTION_H
#define GAME_PLAYER_DETECTION_H

#include <game/mobile.h>

enum PlayerDetection {
    PLAYER_NOT_LOOKED_FOR = -1,
    PLAYER_HIDDEN = 0,
    PLAYER_DETECTED = 1
};

static inline short GetPlayerDetection(const MobileActor* pMobile) {
    return ((pMobile->m_uiActorFlags >> 29) & 3) - 1;
}

static inline void SetPlayerDetection(MobileActor* pMobile, short sDetection) {
    pMobile->m_uiActorFlags &= ~(MOBILE_FLAG_PLAYER_HIDDEN | MOBILE_FLAG_PLAYER_DETECTED);
    pMobile->m_uiActorFlags |= ((sDetection + 1) & 3) << 29;
}

#endif // GAME_PLAYER_DETECTION_H
