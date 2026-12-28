// NiTextureEffect: a texture projected onto the nodes it is attached to, which
// include/ni does not declare yet. Field names follow NetImmerse; the class
// name here is a working name.
#ifndef GAME_TEXTURE_EFFECT_H
#define GAME_TEXTURE_EFFECT_H

#include <game/texture.h>
#include <mw/common.h>
#include <ni/NiDynamicEffect.h>

class TextureEffect : public NiDynamicEffect {
public:
    enum FilterMode { FILTER_BILERP = 1 };
    enum ClampMode { WRAP_S_WRAP_T = 3 };
    enum TextureType { ENVIRONMENT_MAP = 2 };
    enum CoordGenType { SPHERE_MAP = 2 };

    TextureEffect();                           // 0x006e3620
    // Works out the projection for m_iCoordGen again. Working name.
    void UpdateProjection();                   // 0x006e37c0
    void SetName(const char* pcName);          // 0x006ea1a0 (NiObjectNET::SetName)

    char m_padA8[0x108 - 0xA8];                // the projection matrices
    NiPointer<Texture> m_spTexture;            // +0x108
    int m_iFilter;                             // +0x10C
    int m_iClamp;                              // +0x110
    int m_iTextureType;                        // +0x114
    int m_iCoordGen;                           // +0x118
    char m_pad11C[0x148 - 0x11C];
};
MW_ASSERT_OFFSET(TextureEffect, m_spTexture, 0x108);
MW_ASSERT_SIZE(TextureEffect, 0x148);

#endif // GAME_TEXTURE_EFFECT_H
