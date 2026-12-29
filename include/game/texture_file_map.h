// The textures that are loaded, by the path of their file.
#ifndef GAME_TEXTURE_FILE_MAP_H
#define GAME_TEXTURE_FILE_MAP_H

#include <game/data_handler.h>
#include <game/land_texture.h>
#include <ni/NiTMap.h>

extern char g_szTextures[];         // 0x00775a58
extern char g_szIconPathFormat[];   // 0x00775a78: a folder and a name in it

// Null before the game has made it.
typedef NiTMapBase<const char*, CountedReference> TextureFileMap;

static inline TextureFileMap* GetTextureFiles() { return (TextureFileMap*)g_pDataHandler->m_pTextures; }

#endif // GAME_TEXTURE_FILE_MAP_H
