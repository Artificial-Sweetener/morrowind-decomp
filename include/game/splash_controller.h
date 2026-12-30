// The splash controller (MWSE's name for WorldController +0x68): hit effects.
#ifndef GAME_SPLASH_CONTROLLER_H
#define GAME_SPLASH_CONTROLLER_H

#include <game/iterated_list.h>
#include <ni/NiAVObject.h>
#include <ni/NiPoint3.h>

class MobileActor;
class NiNode;
class SourceTexture;

// A splash being shown. Working names here and below.
struct Splash {
    NiNode* m_pNode;         // +0x00
    float m_fTime;           // +0x04: how long it has been shown
    float m_fDuration;       // +0x08
};

class SplashController {
public:
    SplashController();                                  // 0x0054b390
    ~SplashController();                                 // 0x0054b750
    void Spawn(const NiPoint3* pPosition, int iTexture, float fUnused);   // 0x0054bac0
    void SpawnBloodSplash(MobileActor* pDefender, MobileActor* pAttacker);   // 0x0054b8b0: a hit that drew blood
    void Update(float fDeltaTime);                       // 0x0054bc70
    void Remove(Splash* pSplash);                        // 0x0054bc10
    // The first object at or below pObject with a texturing property, after
    // skipping g_iTexturedObjectsToSkip of them; 0 for none.
    NiAVObject* FindTexturedObject(NiAVObject* pObject);   // 0x0054bcd0

    int m_iModelCount;                     // +0x00
    int m_iTextureCount;                   // +0x04
    NiNode* m_apModels[5];                 // +0x08
    float m_afDurations[5];                // +0x1C
    NiPointer<SourceTexture> m_aspSourceTextures[8];   // +0x30: what the properties below show
    NiPointer<NiProperty> m_aspTextures[8];    // +0x50: texturing properties
    IteratedList* m_pSplashes;   // +0x70
};

#endif // GAME_SPLASH_CONTROLLER_H
