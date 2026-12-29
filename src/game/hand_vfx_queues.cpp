// The queues of the spell effects on the player's hands: VC6 makes a function that
// sets each of them up and one that empties it at the end of the game.
#include <game/hand_vfx_queues.h>

std::deque<VisualEffect*> HandVFXQueues::ms_kRight;   // 0x00511ed0, 0x00511f30
std::deque<VisualEffect*> HandVFXQueues::ms_kLeft;    // 0x00512030, 0x00512090
