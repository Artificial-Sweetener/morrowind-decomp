// The spell effects shown on the hands of the player's own view.
#ifndef GAME_HAND_VFX_QUEUES_H
#define GAME_HAND_VFX_QUEUES_H

#include <deque>

struct VisualEffect;

// The effects playing on the player's hands, the latest first. Working names. The two
// are static members of some class: only then does VC6 guard their destructors
// (0x00511f30, 0x00512090) with the bits of a byte (0x007cef38).
struct HandVFXQueues {
    static std::deque<VisualEffect*> ms_kRight;   // 0x007cefc8
    static std::deque<VisualEffect*> ms_kLeft;    // 0x007cf0c8
};

#endif // GAME_HAND_VFX_QUEUES_H
