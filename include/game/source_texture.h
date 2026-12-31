#ifndef GAME_SOURCE_TEXTURE_H
#define GAME_SOURCE_TEXTURE_H

#include <game/texture.h>

class NiSourceTexture : public SourceTexture {
public:
    bool m_bStatic;   // +0x38: the pixels will not change
};
MW_ASSERT_OFFSET(NiSourceTexture, m_bStatic, 0x38);

#endif // GAME_SOURCE_TEXTURE_H
