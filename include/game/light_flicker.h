// What a light's flicker routine is handed.
#ifndef GAME_LIGHT_FLICKER_H
#define GAME_LIGHT_FLICKER_H

#include <ni/NiLight.h>

// A counted pointer to a light, passed by value. ni/NiPointer.h declares no
// copy constructor, and the game calls one here. Working name.
class LightRef {
public:
    LightRef(const LightRef& kOther);                    // 0x0049bc80
    ~LightRef() {
        if (m_pLight) m_pLight->DecRefCount();
    }

    NiLight* m_pLight;                                   // +0x00
};

#endif // GAME_LIGHT_FLICKER_H
